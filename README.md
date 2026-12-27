# MacDock v2 · Edición personal en español

**Autor:** Franco Pantoja ([@iFrancoPantoja](https://github.com/iFrancoPantoja))  
**Plataforma:** Windows 10 / 11 x64  
**Tecnología:** C++20 nativo · Direct2D · DirectComposition (Liquid Glass) · MSVC 2022 + CMake + Ninja  
**Licencia:** MIT

> Edición personal completamente en español de **MacDock v2**, adaptada para Windows x64 con desconexión de servidores externos chinos, integración de festivos de Colombia, monitor de batería para periféricos con pop-ups estilo macOS, Launchpad con elevación de administrador y actualización exclusiva desde este repositorio de GitHub.

---

## Captura de la barra de menú

![Barra de menú de MacDock v2 con batería de auriculares cargando y mouse](docs/screenshots/menu-bar.png)

---

## Características principales

- **Dock Liquid Glass nativo:** renderizado acelerado por GPU con Direct2D y DirectComposition, magnificación suave, reflejos, separador redimensionable (32–76 DIP) y ocultado inteligente al maximizar ventanas.
- **Barra de menú superior:**
  - Iconos del sistema, bandeja de aplicaciones en segundo plano colapsable, Spotlight y Centro de Control.
  - **Monitor de batería de periféricos:** muestra en vivo la batería de auriculares **Corsair HS80 MAX** y mouse **Glorious** (por 2.4 GHz, USB o Bluetooth).
  - **Pop-ups estilo macOS:** aviso flotante superior al conectar a cargar (`Cargando XX%`), al completar la carga (`100%`) y ante batería baja (`≤ 15%`).
  - **Festivos de Colombia:** integrados en el calendario de la barra superior (Ley 51 de 1983 / Ley Emiliani) con meses en español y resumen mensual / próximo festivo.
- **Iconos reales para apps WPF / WinForms en PowerShell:** las herramientas gráficas hospedadas en `powershell.exe` (por ejemplo, *Panel de Proyectos*) conservan su propio icono en lugar de mostrarse como terminal.
- **Launchpad (tecla Windows):**
  - Búsqueda instantánea, categorías y fijado en el Dock.
  - **Ejecutar como administrador:** disponible desde el clic derecho en cualquier app o con `Ctrl + Shift + Enter`.
- **Dynamic Island (`MacDockIsland.exe`):** cápsula flotante en la parte superior para temporizador de enfoque, controles multimedia, alertas y bandeja rápida de archivos.
- **Fondos de pantalla 100% locales:** sin descargas desde servidores externos; permite importar imágenes (`.jpg`, `.png`, `.webp`) o archivos `.zip` y configurar rotación automática.
- **Actualizador conectado a GitHub personal:** consulta únicamente los Releases de `iFrancoPantoja/MacDock-v2` (sin servidores externos ni códigos QR).

---

## Compilación e instalación rápida

Requisitos:
- Visual Studio 2022 Build Tools (C++20 / Desktop development with C++)
- CMake y Ninja

```powershell
# 1. Compilar MacDock.exe y MacDockIsland.exe
.\build.ps1 -SkipTests

# 2. Instalar en %LOCALAPPDATA%\MacDockV2\ y relanzar
.\Cambiar-a-MacDock-v2.ps1
```

---

## Estructura rápida

| Ruta | Descripción |
| :--- | :--- |
| `src/app/PersonalRepoConfig.h` | Configuración del repositorio personal de GitHub (`iFrancoPantoja/MacDock-v2`) |
| `src/shell/PeripheralBattery.*` | Monitoreo HID/Bluetooth y alertas de carga/completo/batería baja |
| `src/shell/UpdateChecker.*` | Comprobador de actualizaciones vía GitHub Releases API |
| `src/shell/WallpaperManager.*` | Gestor de fondos de pantalla locales y rotación |
| `src/ui/ColombiaHolidays.h` | Cálculo de festivos de Colombia (Ley Emiliani) |
| `src/ui/LaunchpadWindow.cpp` | Launchpad con menú contextual y `Ejecutar como administrador` |
| `src/ui/MenuBarWindow.*` | Barra superior Liquid Glass y eventos `WM_DEVICECHANGE` |
| `src/ui/SettingsWindow.cpp` | Preferencias, Centro de Control, fondos locales y ficha *Acerca de* |
| `Cambiar-a-MacDock-v2.ps1` | Script de instalación rápida de `MacDock.exe` y `MacDockIsland.exe` |

---

## Historial de cambios

Consulta [CHANGELOG.md](CHANGELOG.md) para ver el detalle de cada actualización.

## Créditos y licencia

Basado en el proyecto de código abierto **MacDock** bajo licencia [MIT](LICENSE).  
Edición personal y mantenimiento en español por **Franco Pantoja** (`@iFrancoPantoja`).  
Avisos de componentes de terceros en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
