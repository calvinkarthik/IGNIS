# IGNIS Frontend Learning Guide

This folder contains the user-facing dashboard for the IGNIS monitoring system.

## Quick mental model

The frontend is a Next.js App Router project. The most important idea is:

- `src/app` defines routes and page entry points.
- `src/components` contains reusable UI pieces.
- the dashboard reads packets from either:
  - a live WebSocket when `NEXT_PUBLIC_IGNIS_WS_URL` is set, or
  - a deterministic fallback stream when no socket is configured.

## Project layout

- `src/app/layout.tsx` – root HTML shell and metadata.
- `src/app/page.tsx` – renders the home dashboard.
- `src/app/globals.css` – global Tailwind and animation styles.
- `src/components/ignis-dashboard.tsx` – the main IGNIS monitoring UI.
- `src/app/api/voice/route.ts` – lightweight server route that proxies audio generation through ElevenLabs.

## What the dashboard does

The dashboard is designed around a packet contract:

- `status`
- `pixels`
- `temp`
- `humidity`
- `history`

The UI uses that packet to update:

1. the top classification card,
2. the flame pixel gauge,
3. the alert history panel,
4. the voice widget.

## Live data flow

When `NEXT_PUBLIC_IGNIS_WS_URL` is present:

1. the component opens a WebSocket,
2. it parses incoming JSON packets,
3. it replaces the current state with the new packet data.

When the variable is empty:

1. a timer-driven fallback stream is used,
2. `feedPattern` emits packet values on a deterministic interval,
3. the dashboard still renders a valid demo state.

## Voice integration

The voice widget is intentionally split into two layers:

- the UI button lives in `ignis-dashboard.tsx`
- the real audio generation lives in `/api/voice`

This keeps the frontend simple and lets the backend secret key stay on the server.

## Environment variables

Set these in `.env.local`:

- `NEXT_PUBLIC_ELEVENLABS_AGENT_ID` – display label for the voice widget
- `NEXT_PUBLIC_IGNIS_WS_URL` – live packet socket URL
- `ELEVENLABS_API_KEY` – server-only API key for the voice endpoint
- `ELEVENLABS_VOICE_ID` – the voice you want to use for speech generation

## Run locally

```bash
cd QNX/ignis-frontend
npm install
npm run dev
```

Then open `http://localhost:3000`.

## Important lessons

- Do not expose API secrets in client code.
- Keep the dashboard tolerant of missing backend services by using fallback simulation.
- Keep your packet schema stable so the UI can render without breaking.
