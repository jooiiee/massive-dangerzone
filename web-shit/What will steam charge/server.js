// Local test server only: serves www/ and answers /rate.php the same way www/rate.php does
// on the real host (nginx + PHP-FPM), so the site can be tried without PHP installed.
// Run: node server.js  ->  http://localhost:8080

const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = process.env.PORT || 8080;
const API = 'https://www.nordea.se/nd/api/dbf/ca/currencies-v2/open/exchange/basecurrency/SEK?country_code=se';

async function eurRate(markup) {
  const res = await fetch(`${API}&markup=${markup}`);
  if (!res.ok) throw new Error(`Nordea responded ${res.status}`);
  const data = await res.json();
  const eur = data.result.find(r => r.exchange_currency_code === 'EUR');
  if (!eur) throw new Error('EUR missing from Nordea response');
  return eur;
}

http.createServer(async (req, res) => {
  if (req.url === '/rate.php') {
    try {
      // markup=true is Nordea's "Vi säljer" (sell) rate, markup=false is the mid rate.
      const [sell, mid] = await Promise.all([eurRate(true), eurRate(false)]);
      res.writeHead(200, { 'Content-Type': 'application/json' });
      res.end(JSON.stringify({ sell: sell.rate, mid: mid.rate, timestamp: sell.timestamp }));
    } catch (e) {
      res.writeHead(502, { 'Content-Type': 'application/json' });
      res.end(JSON.stringify({ error: e.message }));
    }
    return;
  }

  const file = path.join(__dirname, 'www', req.url === '/' ? 'index.html' : path.normalize(req.url));
  if (!file.startsWith(path.join(__dirname, 'www'))) { res.writeHead(403); res.end(); return; }
  fs.readFile(file, (err, body) => {
    if (err) { res.writeHead(404); res.end('Not found'); return; }
    const types = { '.html': 'text/html; charset=utf-8', '.jpg': 'image/jpeg' };
    res.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
    res.end(body);
  });
}).listen(PORT, () => console.log(`http://localhost:${PORT}`));
