import { readdirSync } from "node:fs";
import { resolve } from "node:path";
import { defineConfig } from "vite";

// One page per generated doc, plus the landing page. The docs are rendered from
// ../../docs/*.md by scripts/gen-pages.mjs before Vite runs, so there is no markdown
// plugin and no runtime markdown parsing.
// The doc pages are generated next to index.html by scripts/gen-pages.mjs, so every page
// sits at the site root and their relative links resolve the same in dev and in dist/.
const root = import.meta.dirname;
const pages = readdirSync(root)
  .filter((file) => file.endsWith(".html") && file !== "404.html")
  .reduce((inputs, file) => {
    inputs[file.replace(/\.html$/, "")] = resolve(root, file);
    return inputs;
  }, {});

export default defineConfig({
  root: import.meta.dirname,
  base: "./",
  build: {
    outDir: resolve(import.meta.dirname, "dist"),
    emptyOutDir: true,
    rollupOptions: { input: pages },
  },
});
