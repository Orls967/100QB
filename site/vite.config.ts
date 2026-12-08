/// <reference types="vitest/config" />
import { defineConfig } from "vite";

export default defineConfig({
  base: "/100QB/",
  build: {
    outDir: "dist",
  },
  test: {
    environment: "node",
  },
});
