// Renders ../content/*.md into standalone HTML pages, one per file.
//
// The sources live under website/content/ rather than docs/, because docs/ is what Pages
// serves: a .md file there is downloaded rather than rendered, and GitHub Pages cannot be
// told to set a Content-Type.
//
// Run before Vite: `npm run build` does it. The output is generated, not committed, so a
// doc change cannot leave a stale page behind.

import { readdir, readFile, mkdir, writeFile, rm, copyFile } from "node:fs/promises";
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

// Supported game builds, straight from versions.toml so the site cannot claim a build the
// signatures do not carry.
async function supportedVersions() {
  const toml = await readFile(resolve(here, "../../versions.toml"), "utf8");
  const match = toml.match(/supported\s*=\s*\[([^\]]*)\]/);
  if (!match) return [];
  return [...match[1].matchAll(/"([^"]+)"/g)].map((m) => m[1]);
}

// Screenshots live in ../../showcase. They are copied into the build and listed in order,
// with the file name as the caption.
async function showcase() {
  const source = resolve(here, "../../showcase");
  const target = resolve(here, "../public/showcase");
  let files = [];
  try {
    files = (await readdir(source))
      .filter((f) => /\.(png|jpe?g|webp|mp4)$/i.test(f))
      .sort();
  } catch {
    return [];
  }
  if (!files.length) return [];
  await mkdir(target, { recursive: true });
  for (const file of files) await copyFile(join(source, file), join(target, file));
  return files.map((file) => ({
    src: `./showcase/${file}`,
    caption: file.replace(/\.[^.]+$/, "").replace(/^\d+[-_]/, "").replace(/[-_]/g, " "),
    video: /\.mp4$/i.test(file),
  }));
}

// The site's own address, used by the sitemap and the llm index.
const SITE = "https://indpriyanshuraj.github.io/mcbe-native-dynamic-brightness/";

// Which pages exist, in the order a reader would meet them.
function sitePages() {
  const seen = new Map();
  for (const [slug, label] of NAV) seen.set(slug, label);
  for (const page of EXTRA) if (!seen.has(page.slug)) seen.set(page.slug, page.title);
  return [...seen].map(([slug, label]) => ({ slug, label }));
}

// sitemap.xml: what a crawler should read. 404 is left out - it is not a page anyone
// should land on from a search.
async function writeSitemap(outDir) {
  const today = new Date().toISOString().slice(0, 10);
  const urls = sitePages()
    .map((page) => {
      const loc = page.slug === "index" ? SITE : `${SITE}${page.slug}.html`;
      return `  <url>\n    <loc>${loc}</loc>\n    <lastmod>${today}</lastmod>\n  </url>`;
    })
    .join("\n");
  const xml = `<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n${urls}\n</urlset>\n`;
  await writeFile(join(outDir, "public", "sitemap.xml"), xml);
}

// llms.txt: a short index for a model reading the site. Plain text, one line per page,
// because anything more elaborate is harder to use than it is to write.
async function writeLlmsTxt(outDir) {
  const lines = [
    "# Dynamic Brightness",
    "",
    "> A native Android mod for Minecraft Bedrock that sets a light level per dimension,",
    "> from 0 (black) to 15 (fully lit), with an optional mode that follows the in-game",
    "> clock. It patches one function in the game and restores it when disabled.",
    "",
    "Source: https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness",
    "Catalogue: https://levimc.org/mods/github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/",
    "",
    "## Pages",
    "",
    ...sitePages().map((page) => {
      const url = page.slug === "index" ? SITE : `${SITE}${page.slug}.html`;
      return `- [${page.label}](${url})`;
    }),
    "",
    "## Notes",
    "",
    "- Supported game builds: 1.26.40 through 1.26.71, Android arm64 only.",
    "- 15 is fully lit; 0 is black. The mod replaces the game's light, so turning it off is",
    "  how the game's own shading returns.",
    "- Settings live in config.json in the mod folder and are edited from the launcher's",
    "  mod menu when it has one.",
    "",
  ];
  await writeFile(join(outDir, "public", "llms.txt"), lines.join("\n"));
}

async function main() {
  // vite build empties dist/, so the two files that are not pages have to be written
  // after it. `--static-only` does just that pass.
  if (process.argv.includes("--static-only")) {
    await writeSitemap(outDir);
    await writeLlmsTxt(outDir);
    console.log("wrote sitemap.xml and llms.txt");
    return;
  }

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

  // Fill the landing page's marked sections so index.html stays hand-written apart from
  // the parts that come from data.
  const index = await readFile(join(outDir, "index.html"), "utf8");
  const versions = await supportedVersions();
  const shots = await showcase();

  const versionRows = versions
    .map((v) => `<tr><td>${v}.*</td><td>supported</td></tr>`)
    .join("\n        ");
  const gallery = shots.length
    ? shots
        .map((shot) =>
          shot.video
            ? `<figure><video src="${shot.src}" controls muted loop></video><figcaption>${shot.caption}</figcaption></figure>`
            : `<figure><img src="${shot.src}" alt="${shot.caption}" loading="lazy"><figcaption>${shot.caption}</figcaption></figure>`,
        )
        .join("\n        ")
    : `<p class="muted">Screenshots are on their way. Until then, the
       <a href="https://github.com/indpriyanshuraj/mcbe-native-dynamic-brightness/releases">release notes</a>
       describe what each build changed.</p>`;

  const filled = index
    .replace(/<!-- versions:start -->[\s\S]*?<!-- versions:end -->/,
             `<!-- versions:start -->\n        ${versionRows}\n        <!-- versions:end -->`)
    .replace(/<!-- showcase:start -->[\s\S]*?<!-- showcase:end -->/,
             `<!-- showcase:start -->\n        ${gallery}\n        <!-- showcase:end -->`);
  await writeFile(join(outDir, "index.html"), filled);

  await writeSitemap(outDir);
  await writeLlmsTxt(outDir);

  console.log(`generated ${files.length - 1 + EXTRA.length} page(s), ${shots.length} screenshot(s)`);
}

await main();
