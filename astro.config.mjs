import { createWriteStream } from "node:fs";
import { readFile, writeFile } from "node:fs/promises";
import { pipeline } from "node:stream/promises";
import { defineConfig } from "astro/config";
import { chromium } from "playwright-core";
import { SitemapStream } from "sitemap";

const site = "https://xzonn.top";
const base = "/PokemonChineseTranslationRevise/";

export default defineConfig({
  site,
  base,
  output: "static",
  build: { format: "file" },
  integrations: [
    {
      name: "han-css",
      hooks: {
        async "astro:build:done"({ assets }) {
          const han = await readFile(new URL(import.meta.resolve("@xzonn/han-css")), "base64");
          const browser = await chromium.launch({ channel: "chrome" });
          try {
            const page = await browser.newPage({ offline: true });
            const typography = await page.evaluateHandle((url) => import(url), `data:text/javascript;base64,${han}`);
            for (const file of [...assets.values()].flat()) {
              if (!file.pathname.endsWith(".html")) {
                continue;
              }
              const html = await readFile(file, "utf8");
              const result = await page.evaluate(
                ({ html, typography }) => {
                  const doc = new globalThis.DOMParser().parseFromString(html, "text/html");
                  typography.renderTypography(doc.body);
                  doc
                    .querySelectorAll("nav > h-hws, .actions > h-hws, .credits > :is(li, p) > h-hws")
                    .forEach((space) => space.remove());
                  return `<!DOCTYPE html>${doc.documentElement.outerHTML}`;
                },
                { html, typography }
              );
              await writeFile(file, result);
            }
          } finally {
            await browser.close();
          }
        },
      },
    },
    {
      name: "sitemap",
      hooks: {
        async "astro:build:done"({ dir, pages }) {
          const urls = pages
            .filter(({ pathname }) => !["DP", "Pt", "HGSS"].includes(pathname))
            .map(({ pathname }) => (pathname ? `${base}${pathname}.html` : base))
            .sort();
          await pipeline(urls, new SitemapStream({ hostname: site }), createWriteStream(new URL("sitemap.xml", dir)));
        },
      },
    },
  ],
});
