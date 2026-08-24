# ducksu-trainer
Osu (stable) trainer for Unix-like systems.

## Themes

The selected theme is stored in the application config directory as `config.json`:

```json
{
  "appearance": {
    "theme": "catppuccin-mocha"
  }
}
```

Catppuccin Mocha is bundled and used as the fallback theme. Additional theme files can be placed in the `themes` directory beside `config.json`; their filename must match the theme's `id`. A custom file with the same ID as a bundled theme overrides the bundled definition.
