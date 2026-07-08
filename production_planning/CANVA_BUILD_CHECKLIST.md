# Canva Build Checklist — 27-Page Workbook Production

## 1) Preflight (Do Before Page Build)

- Confirm page setup: `8.5 x 11 in`, with `0.75 in` margins and `7 x 9.5 in` live area.
- Load and verify fonts in Canva:
  - `Cormorant Garamond` at `28–32pt` (no spacing artifacts)
  - `JetBrains Mono` at `9.5pt` (no line-height collision)
  - `IBM Plex Sans Bold` at `9pt` tracked caps (readable)
- Create and save reusable components:
  - Master checkbox (single source element)
  - Table styles (header/body strokes, row heights)
  - Footer/tag styles (`WSx (n of m)` format)

## 2) Build Order (Risk-Minimized)

1. Build all low-density pages first: `1, 2, 3, 5, 7, 10, 13, 16, 18, 21`
2. Build moderate pages to test constraints: `4, 6, 8, 12, 20`
3. Build corrected-width table pages: `9`, `11A`, `11B`, `15A`, `17A`, `17B`
4. Build confirmed split pages: `14A, 14B, 15B, 17C, 19A, 19B`
5. Apply final footer/page-number pass (`1–27` sequential)

## 3) Table Width Rules (Critical)

- Never auto-distribute 5-column tables on letter pages.
- Use unequal widths for all affected pages:
  - `Page 9` (WS4): `0.4 / 2.5 / 0.6 / 1.5 / 2.0`
  - `Page 11A` Agent Roster: `0.3 / 1.5 / 1.7 / 2.0 / 1.5`
  - `Page 11A` Handoff Rules: `1.0 / 1.0 / 1.8 / 1.7 / 1.5`
  - `Page 15A` Content Plan: `0.5 / 1.2 / 1.0 / 2.5 / 1.8`
  - `Page 17A` System Inventory: `2.0 / 1.8 / 1.2 / 1.0 / 1.0`
  - `Page 17A` Accuracy table: `1.5 / 1.0 / 2.0 / 1.2 / 0.8`

## 4) Type Size Guardrails

- Instruction/body text: **minimum `10pt`**
- General worksheet table body: **minimum `9.5pt`**
- Dense structured tables: **minimum `9pt`**
- Worked example reference tables (`17C`) may use `8.5pt` only for non-fill-in reference content.

## 5) Handwriting Usability QA

- Minimum ruled-line vertical clearance: `0.3 in`
- Preferred on split pages: `0.4 in`
- Print-test at least one representative page from each pattern:
  - Dense table page (`11A` or `17A`)
  - Multi-line fill page (`6` or `8`)
  - Reflection page (`19B` or `21`)

## 6) Decision Gates (If/Then)

- If `Page 6` overflows after typography lock -> split to `6A/6B`
- If `Page 12` file blocks collide with footer -> split to `12A/12B`
- If `Page 20` cannot fit in two columns at `9–9.5pt` -> move Book Resources out of page

## 7) Final QA Pass

- Check all footers for worksheet continuity (`WSx (1 of 2)` etc.)
- Verify checkbox sizing/padding consistency across all pages
- Confirm no table text wraps into illegible two-line fragments in narrow columns
- Export draft PDF and run one print-at-100% pen test
