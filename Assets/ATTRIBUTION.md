# Asset attribution

## Missile artwork

`Assets/Graphics/Missile/Missile.png` and `Assets/Graphics/Missile/Missile_Enemy.png`

- **Source:** Vecteezy, asset `114951` — "World War 2 Vector"
- **Licence:** [Vecteezy Free License](https://www.vecteezy.com/licensing-agreement),
  which permits use with a visible credit and a link back to Vecteezy.
- **Credit:** World War 2 Vectors by Vecteezy — <https://www.vecteezy.com/free-vector/world-war-2>

The original download is kept alongside the derived art as
`Assets/Graphics/Missile/source_vecteezy_world-war-2-vector_114951.svg` for provenance.

### What was changed

The source is a single SVG sheet of eight WW2 missile and bomb illustrations
(1400×980 viewBox, flat fills). Two of the eight were used:

| Game asset | Source position in the sheet | Transform applied |
|---|---|---|
| `Missile.png` | row 1, column 1 (pointed nose, tail fins) | cropped, mirrored horizontally, scaled to 256px wide |
| `Missile_Enemy.png` | row 2, column 3 (blunt nose, tail fins) | cropped, mirrored horizontally, scaled to 256px wide |

Both were rasterised from the vector source at 4× (ImageMagick, 384 DPI) and downsampled,
then mirrored so the nose points along **+X**. The game rotates the sprite to its heading,
so this canonical right-facing orientation is required — see `src/missile.cpp`.

> **Note on the individual artist:** the SVG carries no author metadata, so the credit above
> names Vecteezy and the asset ID, which satisfies the licence's link-back requirement.
> If the Vecteezy download page lists an individual designer, add their name to the credit
> line above — it has deliberately not been guessed at.

## Everything else

All other assets under `Assets/` (aircraft, enemy planes, bullets, coins, explosions,
backgrounds, menu art, font, and sounds) predate this work and shipped with the original
repository. Their provenance is not recorded here.
