# RadioScouter CW Trainer

CW and telegraphy trainer for RadioScouter i Stockholm - SCØUT. It runs entirely in the browser: no backend and no API keys.

Originally built in AI Studio: https://ai.studio/apps/bd51b37d-5c68-40b3-a07a-ebf7f4c20d7e

## Run locally

**Prerequisites:** Node.js 22

1. Install dependencies: `npm install`
2. Start the dev server: `npm run dev` (http://localhost:3000)

## Deploy to Cloud Run

The `Dockerfile` builds the app with Vite and serves the static files with nginx on Cloud Run's `$PORT` (`nginx.conf.template`).

From this folder:

```bash
gcloud run deploy rss-telegrafi --source . --region europe-north1 --allow-unauthenticated
```

No environment variables or secrets are needed.

To try the container locally first:

```bash
docker build -t rss-telegrafi . && docker run --rm -p 8080:8080 rss-telegrafi
```

Commit the `package-lock.json` that `npm install` creates. The Docker build then uses `npm ci` and installs the exact same versions every time.
