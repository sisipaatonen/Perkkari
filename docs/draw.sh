#!/usr/bin/env bash
# Draws docs/ui-mockup.html into docs/ui-mockup.png. Needs Node with Playwright.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
node -e '
const { chromium } = require("playwright");
(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 980, height: 680 }, deviceScaleFactor: 2 });
  await page.goto("file://" + process.cwd() + "/ui-mockup.html");
  await page.evaluate(() => document.fonts.ready);
  await page.screenshot({ path: "ui-mockup.png" });
  await browser.close();
})();'
