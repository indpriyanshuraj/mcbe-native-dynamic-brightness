// Renders ../content/*.md into standalone HTML pages, one per file.
//
// The sources live under website/content/ rather than docs/, because docs/ is what Pages
// serves: a .md file there is downloaded rather than rendered, and GitHub Pages cannot be
// told to set a Content-Type.
//
// Run before Vite: `npm run build` does it. The output is generated, not committed, so a
// doc change cannot leave a stale page behind.

import { readdir, readFile, mkdir, writeFile, rm } from "node:fs/promises";
import { join, resolve, basename } from "node:path";
import { marked } from "marked";

const here = import.meta.dirname;
const docsDir = resolve(here, "../content");
const outDir = resolve(here, "..");

const TITLES = {
  install: "Install",
  settings: "Settings",
  troubleshooting: "Troubleshooting",
};

// Pages rendered from files outside docs/, so the site never restates them.
const EXTRA = [
  { slug: "changelog", title: "Changelog", file: resolve(here, "../../CHANGELOG.md") },
  { slug: "roadmap", title: "Roadmap", file: resolve(here, "../../ROADMAP.md") },
];

const NAV = [
  ["index", "Home"],
  ["install", "Install"],
  ["settings", "Settings"],
  ["troubleshooting", "Troubleshooting"],
  ["changelog", "Changelog"],
  ["roadmap", "Roadmap"],
];

function layout({ title, body, active }) {
  const links = NAV.map(([slug, label]) => {
    const href = slug === "index" ? "./index.html" : `./${slug}.html`;
    const current = slug === active ? ' aria-current="page"' : "";
    return `<a href="${href}"${current}>${label}</a>`;
  }).join("");

  return `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>${title} · Dynamic Brightness</title>
<meta name="description" content="Per-dimension brightness and adaptive day/night for Minecraft Bedrock on Android.">
<link rel="icon" href="./favicon.ico" sizes="any">
<link rel="icon" type="image/png" href="./favicon-32.png" sizes="32x32">
<link rel="apple-touch-icon" href="./apple-touch-icon.png">
<meta name="theme-color" content="#16161b">
<link rel="stylesheet" href="/src/style.css">
</head>
<body>
<header class="top">
  <a class="brand" href="./index.html"><img src="./icon.png" alt="" width="28" height="28">Dynamic Brightness</a>
  <nav>${links}</nav>
</header>
<main>
${body}
</main>
<footer>
  <p>Prerelease software. <a href="https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/blob/main/SUPPORT.md">No support commitment</a> while this is 0.x.</p>
  <p><a href="https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness">Source</a> · <a href="https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases">Releases</a> · <a href="https://levimc.org/mods/github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/">Catalogue</a> · <a href="https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/issues">Issues</a> · <a href="https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/discussions">Discussions</a></p>
</footer>
</body>
</html>
`;
}

async function main() {
  await mkdir(outDir, { recursive: true });

  const files = (await readdir(docsDir)).filter((f) => f.endsWith(".md"));
  for (const file of files) {
    const slug = basename(file, ".md");
    // README is the docs index; the site's landing page is its own file.
    if (slug === "README") continue;
    const source = await readFile(join(docsDir, file), "utf8");
    const title = TITLES[slug] ?? slug;
    const html = layout({
      title,
      active: slug,
      body: marked.parse(source, { mangle: false, headerIds: false }),
    });
    await writeFile(join(outDir, `${slug}.html`), html);
    console.log(`  ${slug}.html`);
  }

  for (const page of EXTRA) {
    const source = await readFile(page.file, "utf8");
    const html = layout({
      title: page.title,
      active: page.slug,
      body: marked.parse(source, { mangle: false, headerIds: false }),
    });
    await writeFile(join(outDir, `${page.slug}.html`), html);
    console.log(`  ${page.slug}.html`);
  }

  console.log(`generated ${files.length - 1 + EXTRA.length} page(s)`);
}

await main();
