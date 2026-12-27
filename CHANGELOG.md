# Historial de cambios · MacDock v2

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
