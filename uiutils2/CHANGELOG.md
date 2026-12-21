# Cambios

## 0.1.0

- Se crea el módulo `simpleutils-GUICompose` con la API `simpleutils::gui::compose`:
  `Composition`, `Composer`, `State<T>`, `remember<T>`, `Modifier`, `Node`,
  `WindowOptions` y `run(...)`.
- Tokens y paletas Bootstrap 5 en `Theme::bootstrap()` / `Theme::palette`.
- Backend nativo encapsulado en `src/backends/wx` con reconciliación por
  clave/posición, layout de filas/columnas con pesos y separación, y controles
  dibujados a medida: botones, campos de texto, casilla, selector, insignia,
  alerta, progreso, separador, espacio, tarjetas, etiquetas y tabla.
- Planificador de recomposición en el bucle de eventos, detección de cambios
  durante el render con reintento hasta estabilizar y limpieza de estado
  recordado por rama.
- Galería de ejemplo `ComposeGallery` con textos en `Message` y pruebas
  `GUICompose.ComposeTests` sin abrir ventanas.
- Paquete CMake `simpleutilsGUICompose` (`simpleutils::GUICompose`), scripts de
  compilación independientes y verificación de frontera del toolkit.
