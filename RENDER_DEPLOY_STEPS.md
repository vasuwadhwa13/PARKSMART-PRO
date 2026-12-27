# PARKSMART PRO - Render deployment

## Render Web Service settings
- Source: `vasuwadhwa13/PARKSMART-PRO`
- Branch: `main`
- Language/runtime: Docker
- Root Directory: blank
- Region: Singapore (or nearest available region)
- Instance: Free for an academic demo
- Environment variables: none required to start; optionally set `PARKSMART_ADMIN_PIN` to change the demo admin PIN.

The Dockerfile compiles the C backend for Linux. The server listens on Render's `PORT` environment variable and binds to all interfaces. Its working directory is `/app/backend`, preserving the existing `../data` paths.

## Important frontend step after backend deploy
After Render succeeds, copy its service URL (for example `https://parksmart-pro.onrender.com`). In `frontend/js/app.js`, set:

```js
const API_BASE = (window.PARKSMART_API_BASE || "https://YOUR-RENDER-SERVICE.onrender.com").replace(/\/$/, "");
const API = API_BASE + "/api";
```

Replace the example hostname with the exact Render URL, commit and push the change to GitHub. Keep the existing CORS headers enabled in `backend/server.c` for the GitHub Pages frontend.

## Demo limitations
- Render Free services may spin down when idle.
- Free services have ephemeral storage. The current text-file data store can reset after a restart/redeploy. Do not use this deployment for real customer or payment data.
- The app is an academic demo; the default admin PIN should be changed using `PARKSMART_ADMIN_PIN` before sharing publicly.
