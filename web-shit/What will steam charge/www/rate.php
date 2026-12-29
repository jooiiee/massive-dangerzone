<?php
// Proxies Nordea's EUR->SEK rates, since Nordea's API sends no CORS headers.
// Returns {"sell": ..., "mid": ..., "timestamp": "..."}; caches for 5 minutes (Nordea's update interval).

const API = 'https://www.nordea.se/nd/api/dbf/ca/currencies-v2/open/exchange/basecurrency/SEK?country_code=se';
define('CACHE_FILE', sys_get_temp_dir() . '/nordea-eur-rate.json');
const CACHE_SECONDS = 300;

header('Content-Type: application/json');
header('Cache-Control: no-store');

function fetchJson(string $url): array {
    if (function_exists('curl_init')) {
        $ch = curl_init($url);
        curl_setopt_array($ch, [CURLOPT_RETURNTRANSFER => true, CURLOPT_TIMEOUT => 10, CURLOPT_FOLLOWLOCATION => true]);
        $body = curl_exec($ch);
        $status = curl_getinfo($ch, CURLINFO_RESPONSE_CODE);
    } else {
        $body = @file_get_contents($url, false, stream_context_create(['http' => ['timeout' => 10]]));
        $status = $body === false ? 0 : 200;
    }
    if ($body === false || $status !== 200) {
        throw new RuntimeException("Nordea responded $status");
    }
    return json_decode($body, true, flags: JSON_THROW_ON_ERROR);
}

function eurRate(bool $markup): array {
    $data = fetchJson(API . '&markup=' . ($markup ? 'true' : 'false'));
    foreach ($data['result'] ?? [] as $row) {
        if ($row['exchange_currency_code'] === 'EUR') {
            return $row;
        }
    }
    throw new RuntimeException('EUR missing from Nordea response');
}

if (is_readable(CACHE_FILE) && time() - filemtime(CACHE_FILE) < CACHE_SECONDS) {
    readfile(CACHE_FILE);
    exit;
}

try {
    // markup=true is Nordea's "Vi säljer" (sell) rate, markup=false is the mid rate.
    $sell = eurRate(true);
    $mid = eurRate(false);
    $json = json_encode(['sell' => $sell['rate'], 'mid' => $mid['rate'], 'timestamp' => $sell['timestamp']]);
    @file_put_contents(CACHE_FILE, $json, LOCK_EX);
    echo $json;
} catch (Throwable $e) {
    // Serve a stale cached rate rather than nothing if Nordea is unreachable.
    if (is_readable(CACHE_FILE)) {
        readfile(CACHE_FILE);
        exit;
    }
    http_response_code(502);
    echo json_encode(['error' => $e->getMessage()]);
}
