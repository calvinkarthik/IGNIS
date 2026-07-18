import fs from "fs";
import path from "path";
import { NextResponse } from "next/server";

export async function GET() {
  const rootDirectory = process.cwd();
  const filePath = path.join(rootDirectory, "data", "file.json");

  if (!fs.existsSync(filePath)) {
    return NextResponse.json(
      {
        error: `Expected data file not found at ${filePath}`,
      },
      { status: 404 },
    );
  }

  const fileData = fs.readFileSync(filePath, "utf8");

  try {
    return NextResponse.json(JSON.parse(fileData));
  } catch {
    return NextResponse.json({
      rootDirectory,
      filePath,
      raw: fileData,
    });
  }
}
