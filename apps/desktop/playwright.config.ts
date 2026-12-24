import { defineConfig } from '@playwright/test';
export default defineConfig({
  testDir: './tests', workers: 1, fullyParallel: false,
  use: { browserName: 'chromium', channel: 'msedge', headless: true, viewport: { width: 1440, height: 1000 }, reducedMotion: 'reduce' },
  reporter: [['list'], ['json', { outputFile: '../../work/verification/ui-report.json' }]],
  outputDir: '../../work/verification/ui-results',
  webServer: { command: 'npm run dev', url: 'http://127.0.0.1:1420', reuseExistingServer: !process.env.CI, timeout: 30000 },
});
