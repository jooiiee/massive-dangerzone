<?php
/*
 * Workshop lookup for the Server Mod List page (index.html in this folder).
 *
 *   GET ws.php?id=<16 hex characters>[&fresh=1]
 *   -> {"id", "found", "name", "version", "size", "unlisted", "private", "blocked", "obsolete",
 *       "deps": [{"id", "name"}, ...]}            (direct dependencies only; the page asks again for theirs)
 *
 * The browser may not read reforger.armaplatform.com itself (the Workshop sends no CORS header), so this
 * script fetches the mod's Workshop page here on the server, reads the JSON the page embeds (__NEXT_DATA__)
 * and returns only the fields above. Only 16-character mod IDs are accepted, so the script cannot be used
 * to fetch any other address. Answers are cached for 6 hours in the system temp folder.
 *
 * Needs PHP 7.4 or newer with the curl extension (php-curl) or allow_url_fopen = On (the default).
 */

declare(strict_types=1);

const WORKSHOP   = 'https://reforger.armaplatform.com/workshop/';
const CACHE_TTL  = 6 * 3600;
const USER_AGENT = 'Mozilla/5.0 (compatible; Server Mod List; +https://games.jooiiee.se/armaserverconftool/)';

function answer(int $status, array $body): void
{
    http_response_code($status);
    header('Content-Type: application/json; charset=utf-8');
    header('X-Content-Type-Options: nosniff');
    header($status === 200 ? 'Cache-Control: public, max-age=3600' : 'Cache-Control: no-store');
    echo json_encode($body, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES);
    exit;
}

/** @return array{0:int,1:string,2:string} HTTP status, body, error text */
function fetch_page(string $url): array
{
    if (function_exists('curl_init')) {
        $ch = curl_init($url);
        curl_setopt_array($ch, [
            CURLOPT_RETURNTRANSFER => true,
            CURLOPT_FOLLOWLOCATION => true,
            CURLOPT_MAXREDIRS      => 3,
            CURLOPT_CONNECTTIMEOUT => 10,
            CURLOPT_TIMEOUT        => 20,
            CURLOPT_USERAGENT      => USER_AGENT,
            CURLOPT_ENCODING       => '',
            CURLOPT_HTTPHEADER     => ['Accept: text/html'],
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
        'header'          => 'User-Agent: ' . USER_AGENT . "\r\nAccept: text/html\r\n",
        'timeout'         => 20,
        'ignore_errors'   => true,      // also return the body of 404 pages
        'follow_location' => 1,
        'max_redirects'   => 3,
    ]]);
    $body = @file_get_contents($url, false, $context);
    $headers = function_exists('http_get_last_response_headers')
        ? (http_get_last_response_headers() ?? [])
        : (get_defined_vars()['http_response_header'] ?? []);
    $status = 0;
    foreach ($headers as $line) {
        if (preg_match('#^HTTP/\S+\s+(\d{3})#', $line, $m)) {
            $status = (int)$m[1];       // the last status line wins (after redirects)
        }
    }
    return [$status, is_string($body) ? $body : '', $body === false ? 'could not reach the Workshop' : ''];
}

function parse_page(string $id, string $html): ?array
{
    if (!preg_match('#<script id="__NEXT_DATA__"[^>]*>(.*?)</script>#s', $html, $m)) {
        return null;
    }
    $next = json_decode($m[1], true);
    if (!is_array($next)) {
        return null;
    }
    $asset = $next['props']['pageProps']['asset'] ?? null;
    if (!is_array($asset)) {
        return ['id' => $id, 'found' => false];
    }
    $deps = [];
    foreach ($asset['dependencies'] ?? [] as $dep) {
        if (is_array($dep) && isset($dep['asset']['id'])) {
            $deps[] = ['id' => strtoupper((string)$dep['asset']['id']), 'name' => (string)($dep['asset']['name'] ?? '')];
        }
    }
    return [
        'id'       => $id,
        'found'    => true,
        'name'     => (string)($asset['name'] ?? ''),
        'version'  => $asset['currentVersionNumber'] ?? null,
        'size'     => $asset['currentVersionSize'] ?? null,
        'unlisted' => !empty($asset['unlisted']),
        'private'  => !empty($asset['private']),
        'blocked'  => !empty($asset['blocked']),
        'obsolete' => !empty($asset['obsolete']),
        'deps'     => $deps,
    ];
}

$id = strtoupper((string)($_GET['id'] ?? ''));
if (!preg_match('/^[0-9A-F]{16}$/', $id)) {
    answer(400, ['error' => 'id must be a 16-character hex mod ID']);
}

$cacheDir = sys_get_temp_dir() . '/armaserverconftool-ws';
$cacheFile = "$cacheDir/$id.json";
if (empty($_GET['fresh']) && is_file($cacheFile) && time() - filemtime($cacheFile) < CACHE_TTL) {
    $cached = json_decode((string)file_get_contents($cacheFile), true);
    if (is_array($cached)) {
        answer(200, $cached);
    }
}

[$status, $html, $error] = fetch_page(WORKSHOP . $id);
if ($status === 404) {
    $data = ['id' => $id, 'found' => false];
} elseif ($status !== 200) {
    answer(502, ['id' => $id, 'error' => $error !== '' ? $error : "the Workshop answered HTTP $status"]);
} else {
    $data = parse_page($id, $html);
    if ($data === null) {
        answer(502, ['id' => $id, 'error' => 'the Workshop page had no mod data (page layout changed?)']);
    }
}

if (is_dir($cacheDir) || @mkdir($cacheDir, 0700, true)) {
    $tmp = "$cacheFile." . getmypid();
    if (@file_put_contents($tmp, json_encode($data, JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES)) !== false) {
        @rename($tmp, $cacheFile);
    }
}
answer(200, $data);
