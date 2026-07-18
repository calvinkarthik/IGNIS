"use client";

import { motion } from "framer-motion";
import { Activity, Flame, Mic, ShieldCheck, Thermometer, Waves } from "lucide-react";
import { useEffect, useMemo, useRef, useState } from "react";

import type { DataPacket, HistoryEntry, PacketStatus } from "@/features/monitoring/types";
import {
  Area,
  AreaChart,
  CartesianGrid,
  ReferenceArea,
  ReferenceLine,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";

const statusStyles: Record<PacketStatus, string> = {
  CLEAR: "border-emerald-400/40 bg-emerald-500/10 text-emerald-200",
  COOKING: "border-amber-400/40 bg-amber-500/10 text-amber-200",
  STEAM: "border-sky-400/40 bg-sky-500/10 text-sky-200",
  FIRE: "border-rose-500/60 bg-rose-500/15 text-rose-100",
};

const statusLabel: Record<PacketStatus, string> = {
  CLEAR: "Clear",
  COOKING: "Cooking",
  STEAM: "Steam",
  FIRE: "Fire",
};

const statusBorderStyles: Record<PacketStatus, string> = {
  CLEAR: "border-emerald-400/30",
  COOKING: "border-amber-400/30",
  STEAM: "border-sky-400/30",
  FIRE: "border-rose-400/50",
};

const feedPattern: Array<{ status: PacketStatus; pixels: number; temp: number; humidity: number }> = [
  { status: "CLEAR", pixels: 210, temp: 31, humidity: 48 },
  { status: "COOKING", pixels: 380, temp: 46, humidity: 58 },
  { status: "STEAM", pixels: 455, temp: 55, humidity: 67 },
  { status: "FIRE", pixels: 680, temp: 82, humidity: 25 },
  { status: "CLEAR", pixels: 190, temp: 34, humidity: 45 },
];

const agentId = process.env.NEXT_PUBLIC_ELEVENLABS_AGENT_ID ?? "ignis-demo-agent";
const wsUrl = process.env.NEXT_PUBLIC_IGNIS_WS_URL ?? "";

function formatTime(timestamp: number) {
  return new Date(timestamp).toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
  });
}

function buildVoiceNarration(packet: DataPacket) {
  const statusText = {
    CLEAR: "Environment is stable.",
    COOKING: "Thermal activity is present but within expected ranges.",
    STEAM: "Steam cluster detected. Watch the moisture trend.",
    FIRE: "Critical fire signature detected. Immediate inspection recommended.",
  };

  return `IGNIS status update. ${statusText[packet.status]} Flame activity is ${packet.pixels} pixels, temperature is ${packet.temp} degrees Celsius, humidity is ${packet.humidity} percent.`;
}

export function IgnisDashboard() {
  const [packet, setPacket] = useState<DataPacket>({
    status: "CLEAR",
    pixels: 210,
    temp: 31,
    humidity: 48,
    history: [
      {
        status: "CLEAR",
        timestamp: "booting",
        detail: "Baseline state stabilized.",
      },
    ],
  });
  const [tick, setTick] = useState(0);
  const [liveMode, setLiveMode] = useState(false);
  const [isVoiceActive, setIsVoiceActive] = useState(false);
  const [voiceStatus, setVoiceStatus] = useState<"ready" | "speaking" | "error">("ready");
  const [voiceMessage, setVoiceMessage] = useState("Secure voice activation ready");
  const audioRef = useRef<HTMLAudioElement | null>(null);

  useEffect(() => {
    if (!wsUrl) {
      const interval = window.setInterval(() => {
        setTick((current) => current + 1);
      }, 3000);

      return () => window.clearInterval(interval);
    }

    const socket = new WebSocket(wsUrl);
    setLiveMode(true);

    socket.addEventListener("open", () => {
      setLiveMode(true);
    });

    socket.addEventListener("message", (event) => {
      try {
        const payload = JSON.parse(event.data as string) as Partial<DataPacket>;
        if (!payload || typeof payload !== "object") {
          return;
        }

        setPacket((current) => {
          const nextPacket: DataPacket = {
            status: payload.status ?? current.status,
            pixels: payload.pixels ?? current.pixels,
            temp: payload.temp ?? current.temp,
            humidity: payload.humidity ?? current.humidity,
            history: Array.isArray(payload.history)
              ? payload.history.slice(0, 8)
              : current.history,
          };

          return nextPacket;
        });
      } catch {
        setLiveMode(false);
      }
    });

    socket.addEventListener("error", () => {
      setLiveMode(false);
    });

    socket.addEventListener("close", () => {
      setLiveMode(false);
    });

    return () => {
      socket.close();
    };
  }, []);

  useEffect(() => {
    if (wsUrl) {
      return;
    }

    const next = feedPattern[tick % feedPattern.length];
    const timestamp = formatTime(Date.now());

    setPacket((current) => {
      const updatedHistory: HistoryEntry[] = [
        {
          status: next.status,
          timestamp,
          detail:
            next.status === "FIRE"
              ? "Critical heat signature detected."
              : next.status === "STEAM"
                ? "Elevated moisture cluster confirmed."
                : next.status === "COOKING"
                  ? "Thermal activity within expected range."
                  : "Environment returned to normal operating range.",
        },
        ...current.history,
      ].slice(0, 8);

      return {
        ...next,
        history: updatedHistory,
      };
    });
  }, [tick, wsUrl]);

  useEffect(() => {
    return () => {
      if (audioRef.current) {
        audioRef.current.pause();
        audioRef.current = null;
      }
    };
  }, []);

  const handleVoiceToggle = async () => {
    if (isVoiceActive) {
      if (audioRef.current) {
        audioRef.current.pause();
        audioRef.current.currentTime = 0;
      }

      setIsVoiceActive(false);
      setVoiceStatus("ready");
      setVoiceMessage("Secure voice activation ready");
      return;
    }

    try {
      setVoiceStatus("speaking");
      setIsVoiceActive(true);
      setVoiceMessage("Requesting voice synthesis...");

      const response = await fetch("/api/voice", {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
        },
        body: JSON.stringify({
          text: buildVoiceNarration(packet),
        }),
      });

      if (!response.ok) {
        const errorPayload = (await response.json().catch(() => ({}))) as { error?: string };
        throw new Error(errorPayload.error ?? "Voice synthesis failed.");
      }

      const blob = await response.blob();
      const url = URL.createObjectURL(blob);
      const audio = new Audio(url);

      audioRef.current = audio;
      audio.addEventListener("ended", () => {
        URL.revokeObjectURL(url);
        audioRef.current = null;
        setIsVoiceActive(false);
        setVoiceStatus("ready");
        setVoiceMessage("Secure voice activation ready");
      });
      audio.addEventListener("error", () => {
        URL.revokeObjectURL(url);
        audioRef.current = null;
        setIsVoiceActive(false);
        setVoiceStatus("error");
        setVoiceMessage("Audio playback failed.");
      });

      await audio.play();
    } catch (error) {
      setIsVoiceActive(false);
      setVoiceStatus("error");
      setVoiceMessage(error instanceof Error ? error.message : "Voice synthesis unavailable");
    }
  };

  const gaugeSeries = useMemo(
    () =>
      Array.from({ length: 16 }, (_, index) => ({
        time: `t${index + 1}`,
        pixels: Math.max(80, packet.pixels + Math.round(Math.sin(index + tick) * 24)),
      })),
    [packet.pixels, tick],
  );

  const isCritical = packet.status === "FIRE";

  return (
    <div className="min-h-screen bg-[radial-gradient(circle_at_top,#12243f,#040814_60%)] text-slate-100">
      <main className="mx-auto flex w-full max-w-7xl flex-col gap-6 px-4 py-6 md:px-8 lg:py-10">
        <div className="flex flex-col gap-4 rounded-3xl border border-white/10 bg-slate-900/70 p-5 shadow-2xl shadow-slate-950/50 backdrop-blur md:flex-row md:items-center md:justify-between">
          <div>
            <p className="text-xs uppercase tracking-[0.35em] text-sky-300">IGNIS Live Monitoring</p>
            <h1 className="mt-2 text-3xl font-semibold text-white md:text-4xl">Smart kitchen hazard watchtower</h1>
          </div>
          <div className="flex items-center gap-3 rounded-full border border-sky-400/40 bg-sky-500/10 px-4 py-2 text-sm text-sky-100">
            <Activity className="h-4 w-4" />
            {liveMode ? "Live websocket stream active" : "Fallback simulated stream active"} · {packet.status}
          </div>
        </div>

        <div className="grid gap-6 lg:grid-cols-[1.2fr_0.9fr]">
          <motion.section
            layout
            className={`relative overflow-hidden rounded-3xl border p-5 transition-all ${statusStyles[packet.status]}`}
          >
            {isCritical ? (
              <motion.div
                className="absolute inset-0 rounded-3xl"
                animate={{ scale: [1, 1.03, 1] }}
                transition={{ duration: 1.8, repeat: Number.POSITIVE_INFINITY }}
              >
                <div className="absolute inset-0 rounded-3xl ring-4 ring-rose-400/40 animate-ping" />
              </motion.div>
            ) : null}

            <div className="relative z-10 flex flex-col gap-5">
              <div className="flex items-start justify-between gap-3">
                <div>
                  <p className="text-xs uppercase tracking-[0.3em] text-slate-300">Central classification card</p>
                  <h2 className="mt-2 text-2xl font-semibold text-white">{statusLabel[packet.status]} state</h2>
                </div>
                <div className="rounded-full border border-white/10 bg-slate-950/50 px-3 py-1 text-xs text-slate-200">
                  WebSocket fallback: synced
                </div>
              </div>

              <div className="grid gap-4 md:grid-cols-3">
                <div className="rounded-2xl border border-white/10 bg-slate-950/45 p-4">
                  <div className="flex items-center gap-2 text-sm text-slate-300">
                    <Flame className="h-4 w-4 text-amber-300" />
                    Flame pixels
                  </div>
                  <p className="mt-3 text-4xl font-semibold text-white">{packet.pixels}</p>
                </div>
                <div className="rounded-2xl border border-white/10 bg-slate-950/45 p-4">
                  <div className="flex items-center gap-2 text-sm text-slate-300">
                    <Thermometer className="h-4 w-4 text-rose-300" />
                    Temperature
                  </div>
                  <p className="mt-3 text-4xl font-semibold text-white">{packet.temp}°C</p>
                </div>
                <div className="rounded-2xl border border-white/10 bg-slate-950/45 p-4">
                  <div className="flex items-center gap-2 text-sm text-slate-300">
                    <Waves className="h-4 w-4 text-sky-300" />
                    Humidity
                  </div>
                  <p className="mt-3 text-4xl font-semibold text-white">{packet.humidity}%</p>
                </div>
              </div>
            </div>
          </motion.section>

          <section className="rounded-3xl border border-white/10 bg-slate-900/70 p-5 shadow-xl shadow-slate-950/40">
            <div className="mb-4 flex items-center justify-between">
              <div>
                <p className="text-xs uppercase tracking-[0.3em] text-slate-300">Voice widget</p>
                <h3 className="mt-2 text-xl font-semibold text-white">ElevenLabs assist</h3>
              </div>
              <div className="rounded-full border border-emerald-400/30 bg-emerald-500/10 px-3 py-1 text-xs text-emerald-100">
                Agent: {agentId}
              </div>
            </div>

            <div className="flex items-center gap-4 rounded-2xl border border-white/10 bg-slate-950/55 p-4">
              <button
                type="button"
                aria-pressed={isVoiceActive}
                onClick={handleVoiceToggle}
                disabled={voiceStatus === "speaking"}
                className={`relative flex h-20 w-20 items-center justify-center rounded-full bg-linear-to-br from-sky-400 to-cyan-500 text-slate-950 shadow-lg shadow-cyan-500/25 transition-transform ${isVoiceActive ? "scale-105" : "scale-100"} ${voiceStatus === "speaking" ? "cursor-wait opacity-90" : "cursor-pointer"}`}
              >
                <Mic className="h-7 w-7" />
                <span className="voice-wave absolute -inset-2 rounded-full border border-cyan-200/30" />
              </button>
              <div className="flex-1">
                <div className="flex items-center gap-2 text-sm text-slate-300">
                  <ShieldCheck className="h-4 w-4 text-emerald-300" />
                  {voiceMessage}
                </div>
                <div className="mt-3 flex items-end gap-1">
                  {[15, 27, 9, 34, 18, 24, 12, 30, 14, 22, 16, 28].map((height, index) => (
                    <span
                      key={index}
                      className={`wave-bar rounded-full ${isVoiceActive ? "bg-cyan-200" : "bg-cyan-300"}`}
                      style={{ height: `${height}px`, opacity: isVoiceActive ? 1 : 0.72 }}
                    />
                  ))}
                </div>
              </div>
            </div>
          </section>
        </div>

        <div className="grid gap-6 lg:grid-cols-[1fr_0.9fr]">
          <section className="rounded-3xl border border-white/10 bg-slate-900/70 p-5 shadow-xl shadow-slate-950/40">
            <div className="mb-4 flex items-center justify-between">
              <div>
                <p className="text-xs uppercase tracking-[0.3em] text-slate-300">Real-time flame pixel gauge</p>
                <h3 className="mt-2 text-xl font-semibold text-white">Vision threshold monitor</h3>
              </div>
              <div className="rounded-full border border-rose-400/30 bg-rose-500/10 px-3 py-1 text-xs text-rose-100">
                Threshold: 500 px
              </div>
            </div>

            <div className="mb-4 grid gap-3 sm:grid-cols-3">
              <div className="rounded-2xl border border-emerald-400/20 bg-emerald-500/10 p-3">
                <div className="text-xs uppercase tracking-[0.25em] text-emerald-100">Current</div>
                <div className="mt-2 text-2xl font-semibold text-white">{packet.pixels}px</div>
              </div>
              <div className="rounded-2xl border border-amber-400/20 bg-amber-500/10 p-3">
                <div className="text-xs uppercase tracking-[0.25em] text-amber-100">Watch zone</div>
                <div className="mt-2 text-2xl font-semibold text-white">351-499</div>
              </div>
              <div className="rounded-2xl border border-rose-400/30 bg-rose-500/10 p-3">
                <div className="text-xs uppercase tracking-[0.25em] text-rose-100">Trigger</div>
                <div className="mt-2 text-2xl font-semibold text-white">≥ 500</div>
              </div>
            </div>

            <div className="h-72 rounded-2xl border border-white/10 bg-slate-950/55 p-3">
              <ResponsiveContainer width="100%" height="100%">
                <AreaChart data={gaugeSeries} margin={{ top: 10, right: 10, left: -20, bottom: 0 }}>
                  <defs>
                    <linearGradient id="pixelFill" x1="0" y1="0" x2="0" y2="1">
                      <stop offset="5%" stopColor="#fb7185" stopOpacity={0.8} />
                      <stop offset="95%" stopColor="#fb7185" stopOpacity={0.05} />
                    </linearGradient>
                  </defs>
                  <CartesianGrid stroke="rgba(148,163,184,0.16)" strokeDasharray="3 3" vertical={false} />
                  <XAxis dataKey="time" stroke="#94a3b8" tick={{ fontSize: 12 }} />
                  <YAxis stroke="#94a3b8" tick={{ fontSize: 12 }} />
                  <Tooltip
                    formatter={(value) => [`${value ?? 0}px`, "Pixels"]}
                    contentStyle={{
                      backgroundColor: "rgba(15, 23, 42, 0.95)",
                      border: "1px solid rgba(148, 163, 184, 0.2)",
                      borderRadius: "16px",
                    }}
                  />
                  <ReferenceArea y1={0} y2={350} fill="#14532d" fillOpacity={0.18} />
                  <ReferenceArea y1={350} y2={500} fill="#f59e0b" fillOpacity={0.16} />
                  <ReferenceArea y1={500} y2={800} fill="#ef4444" fillOpacity={0.18} />
                  <ReferenceLine y={500} stroke="#f8fafc" strokeDasharray="4 4" />
                  <Area type="monotone" dataKey="pixels" stroke="#fb7185" fill="url(#pixelFill)" strokeWidth={3} />
                </AreaChart>
              </ResponsiveContainer>
            </div>
          </section>

          <section className="rounded-3xl border border-white/10 bg-slate-900/70 p-5 shadow-xl shadow-slate-950/40">
            <div className="mb-4 flex items-center justify-between gap-3">
              <div>
                <p className="text-xs uppercase tracking-[0.3em] text-slate-300">Historical alert log</p>
                <h3 className="mt-2 text-xl font-semibold text-white">Recent state changes</h3>
              </div>
              <div className="rounded-full border border-white/10 bg-slate-950/50 px-3 py-1 text-xs text-slate-200">
                Localized time
              </div>
            </div>

            <div className="max-h-88 space-y-3 overflow-y-auto pr-1">
              {packet.history.map((entry, index) => (
                <div
                  key={`${entry.timestamp}-${index}`}
                  className={`flex items-start gap-3 rounded-2xl border bg-slate-950/55 p-3 ${statusBorderStyles[entry.status]}`}
                >
                  <span
                    className={`mt-0.5 inline-flex rounded-full px-2.5 py-1 text-[11px] font-semibold ${statusStyles[entry.status]}`}
                  >
                    {entry.status}
                  </span>
                  <div className="min-w-0 flex-1">
                    <div className="text-sm text-slate-200">{entry.detail}</div>
                    <div className="mt-1 text-xs text-slate-400">{entry.timestamp}</div>
                  </div>
                </div>
              ))}
            </div>
          </section>
        </div>
      </main>
    </div>
  );
}
