# Historial de cambios · MacDock v2

## v4.3.7 (2026-12-30)

### Actualizador nativo, compartir pantalla y rendimiento
- **Actualizador nativo y elevación controlada:** soporte para el intercambio nativo `--apply-update` en `UpdateChecker`, helper de inicio automático elevado (`--autostart-task-enable` / `--autostart-task-delete`) y manifiesto `asInvoker` para evitar avisos innecesarios de UAC.
- **Limpieza en el selector de compartir pantalla (Google Meet / Chrome):** títulos vacíos en las ventanas auxiliares del Dock y `MenuBar` (conservando sus clases Win32 y el título de Dynamic Island para IPC) y exclusión de captura (`WDA_EXCLUDEFROMCAPTURE`) en las capas invisibles de entrada.
- **Mejoras de rendimiento y estabilidad:** nuevo pool de hilos nativo de Windows (`ThreadPool.h`) reemplazando hilos `detached` periódicos y puntuales, detención del timer `kTimerSnapHover` cuando los atajos de ajuste están desactivados y reducción del polling de configuración en disco en Dynamic Island (`1500 ms` frente a `450 ms`).

---

## v4.3.6 (2026-12-28)

### Actualizador automático silencioso en segundo plano
- **Actualización directa desde `.zip` con un solo clic:** al pulsar *Descargar e instalar*, MacDock descarga `MacDock-vX.Y.Z-Windows-x64.zip` en segundo plano con progreso real sin abrir el navegador ni asistentes de instalación.
- **Verificación de integridad antes de aplicar:** comprueba el tamaño y el hash **SHA-256** (desde el `digest` de GitHub Releases o `SHA256SUMS.txt` como respaldo), extrae los archivos en memoria con `miniz` con protección contra Zip-Slip y valida la versión PE de `MacDock.exe` antes de tocar la instalación actual.
- **Reemplazo y reinicio automático sin ventanas extra:** cierra MacDock y Dynamic Island limpiamente guardando la configuración, actualiza `MacDock.exe`, `MacDockIsland.exe` y documentación, y relanza la nueva versión automáticamente (solo solicita permisos de administrador si está instalada en una carpeta protegida).

---

## v4.3.5 (2026-12-28)

### Pantalla completa, traducciones, periféricos y rendimiento
- **Pantalla completa en YouTube y Netflix:** corrección del bug donde la barra superior permanecía visible cubriendo títulos y controles (detección por monitor en orden Z cuando el foco cambia a otro monitor o popup, soporte para apps UWP como Netflix `ApplicationFrameWindow` / `Windows.UI.Core.CoreWindow`, respuesta inmediata a `ABN_FULLSCREENAPP` y consistencia en Dynamic Island).
- **Portapapeles ampliado:** límite de texto aumentado de 16K a 2M caracteres y mejoras en el historial.
- **Traducción completa al español y festivos:** traducciones en app, instalador, notificaciones, Dock, atajos, clima, correo, barra superior (`Escritorio` y nombres desde `WindowTracker`) y mensajes de sistema; soporte de festivos por país.
- **Periféricos y batería:** nueva tarjeta Liquid Glass estilo AirPods para batería y detección rápida de encendido/apagado de auriculares Corsair por dongle 2.4 GHz.
- **Rendimiento, modo juego y actualizador:** optimizaciones en hooks, timers, EcoQoS y GDI; relanzamiento desacoplado tras actualizar mediante tarea programada o WMI; compilación de `MacDockIsland` con `-SkipTests` y mejoras en el workflow de Release.
- **Documentación y licencia:** nuevas capturas en `README.md` y actualización de copyright en `LICENSE`.

---

## v4.3.4 (2026-12-27)

### Seguridad, traducciones y pulido visual
- **Endurecimiento de seguridad:**
  - `AutoStart::SetElevatedEnabled`: valida que `exePath` no contenga comillas ni caracteres de control antes de invocar `schtasks.exe`.
  - `ClipboardService::OpenItem`: restringe enlaces web a esquemas `http://` y `https://` sin caracteres de control.
  - Deshabilitadas las consultas residuales a dominios externos chinos (`c.y.qq.com`, `music.163.com`, `macdock-win.pages.dev`, `macdock-bugs.macdock-cc.workers.dev`).
  - Nueva política [SECURITY.md](SECURITY.md) y archivo **`SHA256SUMS.txt`** publicado junto a cada Release.
  - Nuevo workflow de GitHub Actions (`.github/workflows/release.yml`) para compilar y publicar Releases automáticamente al subir tags `v*`.
- **Traducción completa de textos visibles restantes:** traducidos al español los mensajes y menús visibles de *Dynamic Island*, *Widgets de escritorio*, *Cajas de escritorio*, *Clima*, *Launcher* y diálogos de *Preferencias*.
- **Pulido de botones estilo macOS:** ajustada la altura en apps Electron/IDEs (`34 DIP`) y navegadores (`36 DIP`) para cubrir por completo los botones nativos sin dejar píxeles asomados.

---

## v4.3.3 (2026-12-27)

### Novedades, rendimiento y correcciones
- **Optimizaciones de rendimiento:**
  - Pausa instantánea (0 ms) de los botones Mac al entrar en juegos o pantalla completa.
  - Caché de `IWICImagingFactory` e `ID2D1StrokeStyle` en `MacWindowButtons` (cero asignaciones COM por frame).
  - Timers de respaldo relajados en reposo (`500 ms` en botones Mac y `10 s` en batería de periféricos, manteniendo respuesta instantánea por `SetWinEventHook` y `WM_DEVICECHANGE`).
  - Eliminados los códigos QR chinos embebidos dentro de `MacDock.exe` (**-172 KB** en el ejecutable final).
- **Pop-up estilo AirPods al conectar periféricos:** banner azul flotante superior al encender/conectar los auriculares **Corsair HS80 MAX** o mouse (`🎧 ... · Conectado (XX%)`).
- **Inicio como Administrador (sin UAC):** nuevo interruptor opcional en *Preferencias → Apariencia del Dock → Iniciar con Windows* que registra la tarea programada `\MacDockAutoStart` con privilegios elevados para que los botones Mac controlen también ventanas de Administrador.
- **Botones de ventana estilo macOS (fix Alt+Tab):** re-muestreo diferido del color de barra de título tras `Alt+Tab`/cambio de foco, filtro de ventanas transitorias del selector y ajuste fino en Explorador de Windows 11.

---

## v4.3.2 (2026-12-26)

Primer Release público limpio en GitHub (`iFrancoPantoja/MacDock-v2`).

### Novedades y correcciones
- **Botones de ventana estilo macOS (Direct2D nativo):** nuevo módulo `MacWindowButtons` basado en el diseño probado de `macdock-3.8` (`MacButtons.cs`), portado a C++20 + Direct2D/WIC. Muestra los 3 botones (`🔴 🟡 🟢`) sobre las ventanas de Windows con íconos `× − +` al pasar el mouse, muestreo de color adaptativo de la barra de título, detección de oclusión Z, pausa automática en juegos/pantalla completa y toggle en *Preferencias → Comportamiento*.
- **Reportes vía GitHub Issues:** se desconectó por completo el backend externo chino (`macdock-bugs.macdock-cc.workers.dev`) y los textos residuales en chino de la pestaña *Comentarios*. Ahora abre directamente el formulario prellenado de GitHub Issues.
- **Pop-ups de carga estilo macOS:** alertas flotantes superiores para auriculares **Corsair HS80 MAX** y mouse al conectar a cargar (`Cargando XX%`), al llegar a `100%` y con batería baja (`≤ 15%`), con detección instantánea por `WM_DEVICECHANGE`.
- **Iconos reales para apps GUI en PowerShell:** las ventanas WPF / WinForms (como *Panel de Proyectos*) muestran su icono real en el Dock en lugar del icono de terminal.
- **Launchpad — Ejecutar como administrador:** nueva opción en el menú contextual (clic derecho) y atajo `Ctrl + Shift + Enter`.
- **Acerca de MacDock v2:** eliminados los códigos QR de pago chinos, autoría actualizada a **Franco Pantoja (`@iFrancoPantoja`)** y estado claro de conexión con GitHub Releases.
- **Fondos de pantalla 100% locales:** eliminado el catálogo remoto chino (`macdock-win.pages.dev`).
- **Dynamic Island y limpieza:** `Cambiar-a-MacDock-v2.ps1` ahora también instala `MacDockIsland.exe`; eliminado el apartado *Cuotas de IA*.
- **Limpieza del repositorio:** eliminadas carpetas y documentos obsoletos en chino (`website/`, `promo/`, `changelogs/`, etc.) y traducidas las plantillas de GitHub Issues.

---

## v4.3.1 · Edición personal inicial (2026-12-26)

- Interfaz traducida al español en Preferencias, Centro de control, Notificaciones, Calendario y Actualizador.
- Desconexión del actualizador externo chino (`macdock-win.pages.dev`) y configuración de `src/app/PersonalRepoConfig.h`.
- Corrección de píldoras y etiquetas recortadas en Centro de control, Preferencias y Notificaciones.
- Integración de los festivos de Colombia (Ley 51 de 1983 / Ley Emiliani) en el calendario superior.
