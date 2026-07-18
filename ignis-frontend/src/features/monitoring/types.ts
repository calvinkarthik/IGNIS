export type PacketStatus = "CLEAR" | "COOKING" | "STEAM" | "FIRE";

export type HistoryEntry = {
  status: PacketStatus;
  timestamp: string;
  detail: string;
};

export type DataPacket = {
  status: PacketStatus;
  pixels: number;
  temp: number;
  humidity: number;
  history: HistoryEntry[];
};
