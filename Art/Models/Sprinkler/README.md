# Sprinkler model

`Sprinkler.obj` is the sprinkler's finished model, imported as `/Game/_Main/Environment/Buildings/Workshop/Sprinkler`. It is made in code: `sprinkler.js` writes it from boxes and cylinders.

```
node sprinkler.js Sprinkler.obj
```

- **Materials:** each part names one of the farm pack's colour materials (`Brown`, `DarkBrown`, `Grey`, `DarkGrey`, `Black` in `/Game/_Main/Environment/Buildings/Farm/`). Assign those to the matching slots after importing.
- **Axes:** the file is written with Z up, which is how Unreal reads OBJ.
