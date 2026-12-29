import { readFile, writeFile } from "node:fs/promises";
import { defineConfig } from "astro/config";
import sitemap from "@astrojs/sitemap";
import { chromium } from "playwright-core";

export default defineConfig({
  site: "https://xzonn.top",
  base: "/PokemonChineseTranslationRevise/",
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
    sitemap({
      filter: (url) => !/\/(DP|Pt|HGSS)$/.test(new URL(url).pathname),
      serialize(item) {
        if (!item.url.endsWith("/")) {
          item.url = `${item.url}.html`;
        }
        return item;
      },
    }),
  ],
});
