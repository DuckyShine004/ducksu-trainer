# ducksu-trainer
Osu (stable) trainer for Unix-like systems.

## Themes

The selected theme is stored in the application config directory as `config.json`:

```json
{
  "appearance": {
    "theme": "default"
  }
}
```

The bundled Default theme is used as the fallback, and themes can also be changed from the Settings tab. Both a theme ID (`"default"`) and its filename (`"default.json"`) are accepted in the config.

Additional theme files can be placed in the `themes` directory beside `config.json`; their filename must match the theme's `id`. A custom file with the same ID as a bundled theme overrides the bundled definition and is included in the theme picker.
