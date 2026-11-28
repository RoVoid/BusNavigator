import { defineConfig } from "vite";

export default defineConfig({
	server: {
		proxy: {
			"/routes": "http://localhost:8080",
			"/ws": { target: "ws://localhost:8080", ws: true },
		},
	},
});
