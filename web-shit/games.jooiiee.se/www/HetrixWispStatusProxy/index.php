<?php
/*
 * HetrixTools -> WISP status proxy.
 *
 *   GET /HetrixWispStatusProxy/?key=<access_key>[&server=<name>]
 *
 * HetrixTools cannot send custom headers, so it checks this page instead. This script calls the WISP
 * client API (GET /api/client/servers/<id>/resources) with the Bearer token and the WISP Accept header,
 * reads "status" from the answer and turns it into something an uptime monitor understands:
 *
 * (The live API answers "status": "running" as a word and wants the 8-character short server id,
 *  although the WISP docs show a number and a full UUID. Both forms are handled.)
 *
 *   server running      -> HTTP 200, body starts with "SERVER_UP"
 *   server not running  -> HTTP 503, body starts with "SERVER_DOWN"
 *   WISP not reachable  -> HTTP 502, body starts with "PROXY_ERROR"   (token wrong, panel down, ...)
 *
 * Point a HetrixTools "Website" monitor at this URL and (recommended) set its keyword to SERVER_UP.
 * Settings live in config.php next to this file. The token is never sent to the visitor.
 *
 * Needs PHP 7.4 or newer with the curl extension (php-curl) or allow_url_fopen = On (the default).
 */

declare(strict_types=1);

const STATUS_NAMES = [0 => 'offline', 1 => 'running', 2 => 'starting', 3 => 'stopping'];
const USER_AGENT   = 'HetrixWispStatusProxy/1.0 (+https://games.jooiiee.se/HetrixWispStatusProxy/)';

function reply(int $code, string $text): void
{
    http_response_code($code);
    header('Content-Type: text/plain; charset=utf-8');
    header('X-Content-Type-Options: nosniff');
    header('Cache-Control: no-store, max-age=0');
    header('X-Robots-Tag: noindex');
    echo $text, "\n";
    exit;
}

/** @return array{0:int,1:string,2:string} HTTP status, body, error text */
function fetch_json(string $url, array $headers, int $timeout): array
{
    if (function_exists('curl_init')) {
        $ch = curl_init($url);
        curl_setopt_array($ch, [
            CURLOPT_RETURNTRANSFER => true,
            CURLOPT_FOLLOWLOCATION => false,
            CURLOPT_CONNECTTIMEOUT => min(10, $timeout),
            CURLOPT_TIMEOUT        => $timeout,
            CURLOPT_USERAGENT      => USER_AGENT,
            CURLOPT_ENCODING       => '',
            CURLOPT_HTTPHEADER     => $headers,
        ]);
        $body = curl_exec($ch);
        $status = (int)curl_getinfo($ch, CURLINFO_RESPONSE_CODE);
        $error = $body === false ? curl_error($ch) : '';
        curl_close($ch);
        return [$status, is_string($body) ? $body : '', $error];
    }
    if (!ini_get('allow_url_fopen')) {
        return [0, '', 'the web server needs php-curl or allow_url_fopen = On'];
    }
    $context = stream_context_create(['http' => [
        'method'          => 'GET',
        'header'          => 'User-Agent: ' . USER_AGENT . "\r\n" . implode("\r\n", $headers) . "\r\n",
        'timeout'         => $timeout,
        'ignore_errors'   => true,
        'follow_location' => 0,
    ]]);
    $body = @file_get_contents($url, false, $context);
    $responseHeaders = function_exists('http_get_last_response_headers')
        ? (http_get_last_response_headers() ?? [])
        : (get_defined_vars()['http_response_header'] ?? []);
    $status = 0;
    foreach ($responseHeaders as $line) {
        if (preg_match('#^HTTP/\S+\s+(\d{3})#', $line, $m)) {
            $status = (int)$m[1];
        }
    }
    return [$status, is_string($body) ? $body : '', $body === false ? 'could not reach the panel' : ''];
}

/** WISP has answered both "running" and 1 for the same state; this turns either into the word. */
function status_name($status): string
{
    if (is_numeric($status)) {
        return STATUS_NAMES[(int)$status] ?? 'unknown';
    }
    return strtolower(trim((string)$status));
}

/** Turns the (trimmed) WISP resources answer into [http code, text]. */
function describe(array $data, array $upStatuses, string $name): array
{
    $status = (string)$data['status'];
    $up = in_array($status, $upStatuses, true);

    $lines = [($up ? 'SERVER_UP' : 'SERVER_DOWN'), "server: $name", "status: $status"];
    if (($data['maxplayers'] ?? 0) > 0) {
        $lines[] = 'players: ' . (int)$data['players'] . '/' . (int)$data['maxplayers'];
    }
    return [$up ? 200 : 503, implode("\n", $lines)];
}

// ---- settings -------------------------------------------------------------------------------------

$config = is_file(__DIR__ . '/config.php') ? require __DIR__ . '/config.php' : null;
if (!is_array($config)) {
    reply(500, "PROXY_ERROR\nconfig.php is missing");
}
$token = (string)(getenv('WISP_API_TOKEN') ?: ($config['api_token'] ?? ''));
$panel = rtrim((string)($config['panel_url'] ?? ''), '/');
$servers = (array)($config['servers'] ?? []);
$accessKey = (string)($config['access_key'] ?? '');
$upStatuses = array_map('status_name', (array)($config['up_statuses'] ?? ['running']));
$cacheSeconds = max(0, (int)($config['cache_seconds'] ?? 20));
$timeout = max(3, (int)($config['timeout_seconds'] ?? 15));

if ($token === '' || strpos($token, 'PASTE') === 0) {
    reply(500, "PROXY_ERROR\nno WISP API token set in config.php");
}
if ($panel === '' || $servers === []) {
    reply(500, "PROXY_ERROR\npanel_url and servers must be set in config.php");
}

// ---- who may ask ----------------------------------------------------------------------------------

if ($accessKey !== '' && !hash_equals($accessKey, (string)($_GET['key'] ?? ''))) {
    reply(403, "PROXY_ERROR\nwrong or missing key");
}

$name = (string)($_GET['server'] ?? array_key_first($servers));
if (!isset($servers[$name])) {
    reply(404, "PROXY_ERROR\nunknown server name");
}
// The client API only knows the 8-character short id (the first block of the full UUID).
$serverId = strtolower(substr(trim((string)$servers[$name]), 0, 8));
if (!preg_match('/^[0-9a-f]{8}$/', $serverId)) {
    reply(500, "PROXY_ERROR\nserver id for '$name' in config.php looks wrong");
}

// ---- short cache, so several HetrixTools locations checking at once only cost one panel call -------

$cacheFile = sys_get_temp_dir() . '/hetrix-wisp-' . md5($panel . '|' . $serverId) . '.json';
$data = null;
if ($cacheSeconds > 0 && is_file($cacheFile) && time() - filemtime($cacheFile) < $cacheSeconds) {
    $cached = json_decode((string)@file_get_contents($cacheFile), true);
    if (is_array($cached) && isset($cached['status'])) {
        $data = $cached;
    }
}

// ---- ask WISP -------------------------------------------------------------------------------------

if ($data === null) {
    [$code, $body, $error] = fetch_json("$panel/api/client/servers/$serverId/resources", [
        'Accept: application/vnd.wisp.v1+json',
        'Content-Type: application/json',
        'Authorization: Bearer ' . $token,
    ], $timeout);

    if ($code === 0) {
        reply(502, "PROXY_ERROR\n" . ($error !== '' ? $error : 'no answer from the panel'));
    }
    if ($code === 401 || $code === 403) {
        reply(502, "PROXY_ERROR\nthe panel refused the API token (HTTP $code)");
    }
    if ($code !== 200) {
        reply(502, "PROXY_ERROR\nthe panel answered HTTP $code");
    }
    $decoded = json_decode($body, true);
    if (!is_array($decoded) || !isset($decoded['status']) || !is_scalar($decoded['status'])) {
        reply(502, "PROXY_ERROR\nthe panel answer had no status field");
    }
    // Keep only what this page shows, not the whole resource dump.
    $query = is_array($decoded['query'] ?? null) ? $decoded['query'] : [];
    $data = [
        'status'     => status_name($decoded['status']),
        'players'    => (int)($query['numplayers'] ?? count((array)($query['players'] ?? []))),
        'maxplayers' => (int)($query['maxplayers'] ?? 0),
    ];
    if ($cacheSeconds > 0) {
        $tmp = "$cacheFile." . getmypid();
        if (@file_put_contents($tmp, json_encode($data)) !== false) {
            @rename($tmp, $cacheFile);
        }
    }
}

[$code, $text] = describe($data, $upStatuses, $name);
reply($code, $text);
