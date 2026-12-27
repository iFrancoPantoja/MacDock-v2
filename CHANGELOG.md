# MacDock v2 · Edición personal en español

## 2026-12-26 · Actualización de mejoras y correcciones

- **Pop-ups de carga estilo macOS para periféricos (Corsair HS80 MAX y mouse):**
  - Detección de transición a estado de carga/USB (`isChargingAlert`), carga completada (`100%`) y batería baja (`≤ 15%`) tanto para auriculares como para mouse.
  - Respuesta casi instantánea al conectar/desconectar el cable USB mediante `WM_DEVICECHANGE` y sondeo reducido a 4 segundos.
  - Nueva píldora Liquid Glass flotante en la parte superior (`DockFloatingTipWindow::ShowTopAlert`) con indicador de color (verde para cargando/100%, ámbar para batería baja).
- **Iconos reales para apps GUI en PowerShell (WPF / WinForms):**
  - Se corrigió el icono de *Panel de Proyectos* (y otras ventanas `HwndWrapper[` / `WindowsForms`) para leer su `HICON` real vía `WM_GETICON` en lugar de ser sobrescrito por el icono de terminal.
- **Launchpad — Ejecutar como administrador:**
  - Nueva opción *«Ejecutar como administrador»* en el menú contextual de Launchpad (clic derecho) y soporte para el atajo `Ctrl + Shift + Enter`.
  - Implementado `Launcher::LaunchAsAdmin` usando `ShellExecuteExW` con verbo `runas` y resolución de entradas `shell:AppsFolder\`.
- **Acerca de MacDock v2:**
  - Eliminados los códigos QR de pago chinos (WeChat / Alipay) de la pestaña *Acerca de*.
  - Actualizada la autoría a **Franco Pantoja (`@iFrancoPantoja`)** con enlace directo al repositorio `iFrancoPantoja/MacDock-v2` y botón de búsqueda de actualizaciones.
  - Mejorado `UpdateChecker` para distinguir HTTP `404` de errores de red: cuando aún no existen Releases publicados en GitHub, informa claramente que está conectado al repositorio.
- **Fondos de pantalla 100% locales:**
  - Eliminada por completo la conexión externa al catálogo chino (`macdock-win.pages.dev`).
  - La galería ahora escanea únicamente carpetas locales (`%APPDATA%\MacDock\wallpapers`, carpeta local `wallpapers` y carpeta personalizada) con todos los mensajes en español.
- **Limpieza de interfaz e instalación de Dynamic Island:**
  - Eliminado el apartado *Cuotas de IA* de Preferencias, Widgets y el buscador interno.
  - `Cambiar-a-MacDock-v2.ps1` ahora también detiene y copia `MacDockIsland.exe` a `%LOCALAPPDATA%\MacDockV2\` para que *Dynamic Island* funcione al activarse.
- **Documentación:**
  - Nuevo `README.md` completamente en español con captura real de la barra de menú (`docs/screenshots/menu-bar.png`).

---

## 2026-12-26 · Edición personal inicial

- Interfaz traducida al español en Preferencias, Centro de control, Notificaciones, Calendario y Actualizador.
- Se desconectó el comprobador de actualizaciones del servidor chino oficial (`macdock-win.pages.dev`).
- Configuración centralizada del repositorio personal de GitHub en `src/app/PersonalRepoConfig.h`.
- Corrección de píldoras y etiquetas recortadas en Centro de control, Preferencias y cabecera de Notificaciones.
- Corrección del recorte a 2 caracteres en los nombres de los temas de apariencia (`Amanecer`, `Noche`, `Enfoque`).
- Integración de los festivos de Colombia (Ley 51 de 1983 / Ley Emiliani) en el calendario de la barra superior.

## Base v4.3.1

- Búsqueda instantánea en Preferencias (Ctrl+F, flechas, Enter, Alt+flechas y Ctrl+Tab).
- Vista previa de esquemas Liquid Glass con opción de deshacer.
- Soporte para arrastrar el separador del Dock para redimensionar iconos (32–76 DIP).
- Mejoras de estabilidad en Spotlight, Búsqueda rápida, Portapapeles y Dynamic Island.
- Conmutador de inicio con Windows sincronizado con la configuración real del sistema.
