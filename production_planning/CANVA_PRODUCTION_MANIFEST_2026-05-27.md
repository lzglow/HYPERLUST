# Canva Production Manifest — Stop Prompting. Start Operating.

**Date:** 2026-05-27  
**Source:** Layout Risk Pass (production review)  
**Target build:** **27 pages** (RED + ORANGE splits applied)

## Final Build Sequence (Recommended)

| Final # | Final Label | Original Page | Page Name | Build Decision |
|---:|---|---:|---|---|
| 1 | 1 | 1 | Cover | Build as-is |
| 2 | 2 | 2 | How to Use This Workbook | Build as-is |
| 3 | 3 | 3 | What’s Inside (Overview Map) | Build as-is |
| 4 | 4 | 4 | WS1: Your AI Audit | Build + test (no default split) |
| 5 | 5 | 5 | Part 1 Divider | Build as-is |
| 6 | 6 | 6 | WS2: Master Context Template | Build + test (no default split) |
| 7 | 7 | 7 | Part 2 Divider | Build as-is |
| 8 | 8 | 8 | WS3: Agent Design Canvas | Build + test (no default split) |
| 9 | 9 | 9 | WS4: Workflow Mapping Template | One page; manual unequal table widths |
| 10 | 10 | 10 | Part 3 Divider | Build as-is |
| 11 | 11A | 11 | WS5: System Overview, Agent Roster & Handoffs | **Split** |
| 12 | 11B | 11 | WS5: Failure Protocols & Performance Metrics | **Split** |
| 13 | 12 | 12 | WS6: Memory & Knowledge System Planner | Build + test (no default split) |
| 14 | 13 | 13 | Part 4 Divider | Build as-is |
| 15 | 14A | 14 | WS7: Core Offer & Tier Design | **Split** |
| 16 | 14B | 14 | WS7: Pricing, Channel & Targets | **Split** |
| 17 | 15A | 15 | WS8: Pre-Launch, Content Plan & Launch Day | **Split** |
| 18 | 15B | 15 | WS8: Post-Launch, Results & Next Steps | **Split** |
| 19 | 16 | 16 | Part 5 Divider | Build as-is |
| 20 | 17A | 17 | WS9: Inventory, Accuracy & Oversight | **Split** |
| 21 | 17B | 17 | WS9: Privacy, Quality, Schedule & Score | **Split** |
| 22 | 17C | 17 | WS9 Worked Example (Marcus Chen) | **Split** |
| 23 | 18 | 18 | Part 6 Divider | Build as-is |
| 24 | 19A | 19 | 30-Day Action Plan — Weeks 1 & 2 | **Split** |
| 25 | 19B | 19 | 30-Day Action Plan — Weeks 3 & 4 | **Split** |
| 26 | 20 | 20 | Resource Hub | One page; strict 2-column layout |
| 27 | 21 | 21 | Notes & Reflections | Build as-is |

## Split Summary Applied in this Manifest

- **Confirmed RED splits:** `14 -> 14A/14B`, `15 -> 15A/15B`, `17 -> 17A/17B/17C`, `19 -> 19A/19B`
- **Applied ORANGE split:** `11 -> 11A/11B`
- **Not auto-split (test first):** `4`, `6`, `8`, `12`, `20`
- **No split by design:** `9` (column-width correction only)

## Production Gates (Build/Test Before Optional Split)

- `WS1` (`Page 4`): if maturity cards cannot breathe at 2×2, stack cards vertically.
- `WS2` (`Page 6`): split to `6A/6B` only if 8 rules + voice examples overflow.
- `WS3` (`Page 8`): reduce Section 5 fill-in zones to 2 lines each if tight.
- `WS6` (`Page 12`): split to `12A/12B` only if file blocks push below footer.
- `Resource Hub` (`Page 20`): keep one page with true 2-column layout.

## Numbering Policy

- **Recommended:** sequential Canva page numbers `1–27`.
- Keep worksheet IDs (`11A`, `14B`, etc.) in badges/footers for source traceability.

## Non-Workbook Bonus Pages

- Keep Pages `22–28` from master content **out** of this Canva workbook.
- Exception option: include quick-reference insert (source bonus `Page 28`) as a separate add-on page if approved.
