import { NextRequest, NextResponse } from "next/server";

export async function POST(request: NextRequest) {
  const apiKey = process.env.ELEVENLABS_API_KEY;
  const voiceId = process.env.ELEVENLABS_VOICE_ID;

  if (!apiKey || !voiceId) {
    return NextResponse.json(
      {
        error:
          "Missing ELEVENLABS_API_KEY or ELEVENLABS_VOICE_ID. Add them to your environment before using the voice endpoint.",
      },
      { status: 500 },
    );
  }

  let body: { text?: string };

  try {
    body = (await request.json()) as { text?: string };
  } catch {
    return NextResponse.json({ error: "Invalid request payload." }, { status: 400 });
  }

  const text = body.text?.trim();

  if (!text) {
    return NextResponse.json({ error: "A non-empty text value is required." }, { status: 400 });
  }

  const response = await fetch(`https://api.elevenlabs.io/v1/text-to-speech/${voiceId}`, {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
      "xi-api-key": apiKey,
    },
    body: JSON.stringify({
      text,
      model_id: "eleven_multilingual_v2",
      voice_settings: {
        stability: 0.4,
        similarity_boost: 0.85,
      },
    }),
  });

  if (!response.ok) {
    const detail = await response.text();

    return NextResponse.json(
      {
        error: `ElevenLabs request failed with status ${response.status}. ${detail}`,
      },
      { status: 500 },
    );
  }

  const buffer = Buffer.from(await response.arrayBuffer());

  return new NextResponse(buffer, {
    status: 200,
    headers: {
      "Content-Type": "audio/mpeg",
      "Cache-Control": "no-store",
    },
  });
}
