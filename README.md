# MacDock v2

Dale a **Windows 10 / 11 (x64)** una experiencia fluida estilo macOS con **Liquid Glass acelerado por GPU**, completamente en español, sin Electron y sin inyectar código en otras aplicaciones.

Dock con efecto lupa · Barra superior multimonitor · Botones de ventana Mac · Dynamic Island · Launchpad · Spotlight · Batería de periféricos · Actualizador automático

**C++20 nativo · Direct2D + DirectComposition · ~0–1 % de CPU en reposo · Reversible en cualquier momento**

[Descargar última versión](https://github.com/iFrancoPantoja/MacDock-v2/releases/latest) · [Vista previa](#vista-previa) · [Qué incluye](#qué-incluye) · [Consumo real](#consumo-real) · [Instalación](#instalación-y-actualizaciones) · [Atajos](#atajos-de-teclado) · [Preguntas frecuentes](#preguntas-frecuentes)

---

## ¿Qué es MacDock v2?

**MacDock v2** es una suite de escritorio nativa escrita en **C++20** sobre Win32, **Direct2D** y **DirectComposition** (`MacDock.exe`), acompañada por un proceso independiente opcional para la **Dynamic Island** (`MacDockIsland.exe`).

- **Sin dependencias externas:** compilado con CRT estático. No instala Electron, Rainmeter ni runtimes adicionales.
- **Sin inyección de código:** tanto el Dock como la barra superior y los botones de ventana funcionan mediante capas nativas de Windows, sin modificar ejecutables ni procesos de terceros.
- **Reversible:** al cerrar MacDock, la barra de tareas nativa de Windows se restaura automáticamente.
- **Privado y local:** los fondos de pantalla son 100 % locales y las actualizaciones se consultan exclusivamente en los Releases de este repositorio.

> Proyecto independiente de código abierto. No está afiliado ni respaldado por Apple.

---

## Vista previa

**Barra de menú superior:**

![Barra de menú de MacDock v2 con batería de auriculares cargando y mouse](docs/screenshots/menu-bar.png)

**Botones de ventana estilo macOS:**

<img width="401" height="77" alt="image" src="https://github.com/user-attachments/assets/cbe145b0-3751-4ccc-a96f-19b0afa373ed" />

**Centro de control:**

<img width="426" height="529" alt="image" src="https://github.com/user-attachments/assets/bf80b79a-b8c1-4279-bb1e-4e0164fdcae5" />

**Dock inferior:**

<img width="998" height="147" alt="image" src="https://github.com/user-attachments/assets/b2092480-b62d-47d0-9566-29289fde4814" />

**Bandeja de apps en segundo plano:**

<img width="408" height="479" alt="image" src="https://github.com/user-attachments/assets/99e3cbf8-ced7-4e6a-b2ec-b89973d52f06" />

**Vista de escritorio completa:**

<img width="1919" height="1079" alt="image" src="https://github.com/user-attachments/assets/e7795660-66ae-4c32-b9c9-a051c7bc1c0f" />

---

## Qué incluye

### Dock Liquid Glass (GPU)
- Aceleración por hardware con **Direct2D** y **DirectComposition**, efecto lupa suave, reflejos y separador redimensionable (32–76 DIP).
- Pilas (*Stacks*), ocultado inteligente al maximizar ventanas, soporte multimonitor e indicadores para aplicaciones activas y notificaciones.
- **Iconos reales para apps GUI en PowerShell:** las ventanas WPF / WinForms (como *Panel de Proyectos*) conservan su propio icono en lugar del icono genérico de terminal.

### Barra de menú superior
- Soporte para uno o varios monitores, bandeja colapsable de apps en segundo plano, menú del sistema y acceso rápido al **Centro de Control**.
- **Centro de Notificaciones** con banners Liquid Glass e historial.
- **Festivos integrados por país** en el calendario superior (incluyendo festivos de Colombia según la Ley 51 de 1983 / Ley Emiliani).

### Batería de periféricos y alertas estilo AirPods
- Lectura en vivo para auriculares **Corsair HS80 MAX** y mouse **Glorious** (dongle 2.4 GHz, USB o Bluetooth).
- Pop-ups flotantes superiores al encender o conectar (`Conectado`), al enchufar a cargar (`Cargando XX%`), al llegar al `100 %` y con batería baja (`≤ 15 %`).

### Botones de ventana estilo macOS
- Capa nativa en Direct2D con los 3 círculos (`🔴 🟡 🟢`) sobre las ventanas de Windows.
- Muestreo adaptativo del color de la barra de título, respeto por la oclusión Z, pausa instantánea en juegos o pantalla completa y opción para activarlos o desactivarlos desde *Preferencias → Comportamiento*.

### Dynamic Island (`MacDockIsland.exe`)
- Se ejecuta en un proceso aislado para no afectar la estabilidad del Dock.
- Controles multimedia con carátula y letras, temporizador de enfoque (Pomodoro) y bandeja rápida para arrastrar y compartir archivos.

### Productividad y personalización
- **Launchpad:** búsqueda instantánea, categorías y opción **«Ejecutar como administrador»** (clic derecho o `Ctrl + Shift + Enter`).
- **Spotlight y Búsqueda rápida:** buscador de apps, archivos y calculadora, junto con **portapapeles persistente** (límite ampliado a 2 millones de caracteres).
- **Mission Control, Stage Manager, Widgets y Cajas de escritorio:** organización de ventanas y archivos directamente sobre el escritorio.
- **Fondos de pantalla locales:** importa tus imágenes (`.jpg`, `.png`, `.webp`) o archivos `.zip` y programa rotación automática sin depender de servidores externos.

### Modo Gaming y actualizaciones automáticas
- **Detección de pantalla completa y juegos:** oculta el Dock y la barra superior (incluido vídeo en YouTube y Netflix), suspende animaciones y activa modo de bajo consumo (EcoQoS) en juegos.
- **Actualizador automático desde GitHub Releases:** descarga el paquete `.zip` en segundo plano, verifica tamaño, hash **SHA-256** y versión PE en memoria antes de tocar tu instalación, y reinicia la app automáticamente.

---

## Consumo real

Medición típica en reposo en Windows 11 x64 (con 2 monitores):

| Proceso | RAM aproximada | CPU en reposo |
| --- | --- | --- |
| `MacDock.exe` (Dock + barra superior en 2 monitores + botones Mac + Liquid Glass GPU) | ~115–135 MB | ~0–1 % |
| `MacDock.exe --watchdog` (guardián de recuperación) | ~11 MB | ~0 % |
| `MacDockIsland.exe` *(opcional, Dynamic Island)* | ~35–55 MB | ~0–1 % |

> **¿Por qué usa ~120 MB de RAM si no usa Electron?**  
> Porque las superficies de desenfoque **Liquid Glass** por GPU (**Direct2D / DirectComposition**), las cachés de iconos de alta resolución, el soporte multimonitor, las vistas integradas (Launchpad, Widgets, Centro de Control) y los componentes WinRT se mantienen residentes en memoria para responder al instante sin tirón ni recargas. Aun así, el consumo de **CPU en reposo ronda el 0–1 %**, y al entrar en un juego o vídeo en pantalla completa MacDock pausa animaciones y reduce su prioridad automáticamente. Si quieres aún menos consumo, puedes desactivar la Dynamic Island o los módulos que no necesites desde *Preferencias*.

---

## Instalación y actualizaciones

1. Ve a **[GitHub Releases](https://github.com/iFrancoPantoja/MacDock-v2/releases/latest)**.
2. Descarga **`MacDock-v4.3.7-Windows-x64.zip`**.
3. Descomprime la carpeta donde prefieras y ejecuta **`MacDock.exe`**.
   - Mantén **`MacDockIsland.exe`** en la misma carpeta si deseas usar la Dynamic Island.
4. Si Windows muestra el aviso de *SmartScreen*, haz clic en **Más información → Ejecutar de todas formas**. Ocurre porque los binarios no cuentan con firma digital comercial; el código fuente está disponible aquí y puedes comprobar el hash con `SHA256SUMS.txt` (ver [SECURITY.md](SECURITY.md)).

### Actualizaciones automáticas
Desde *Preferencias → Acerca de / Versión*, MacDock comprueba si hay una versión nueva en este repositorio, la descarga en segundo plano con verificación **SHA-256** y la aplica con un solo clic.

### Desinstalar o revertir
1. Cierra MacDock desde la barra superior o el icono del área de notificación (la barra de tareas de Windows vuelve sola).
2. Si activaste el inicio automático, desactívalo primero en *Preferencias* (o elimina la tarea programada `\MacDockAutoStart` si usaste el modo Administrador).
3. Borra la carpeta donde descomprimiste MacDock.

---

## Atajos de teclado

Para no interferir con otros programas, los **atajos globales vienen desactivados por defecto**. Puedes activarlos y personalizarlos en *Preferencias → Atajos de teclado*.

| Atajo predeterminado | Acción |
| --- | --- |
| `Ctrl + Alt + L` | Abrir / cerrar Launchpad |
| `Ctrl + Alt + F` | Abrir Spotlight |
| `Doble Ctrl` *(opcional)* | Búsqueda rápida e historial del portapapeles |
| `Ctrl + Alt + ↑` | Mission Control |
| `Ctrl + Alt + S` | Stage Manager |
| `Ctrl + Alt + C` | Centro de Control |
| `Ctrl + Alt + N` | Centro de Notificaciones |
| `Ctrl + Alt + T` | Mostrar / ocultar la barra de tareas de Windows |

---

## Preguntas frecuentes

- **¿Es seguro? ¿Modifica archivos de Windows?**  
  No inyecta código en otras aplicaciones ni altera archivos del sistema. Solo pide elevación opcional si activas «Iniciar como Administrador» para que los botones estilo macOS puedan controlar también ventanas elevadas.

- **¿Funciona con varios monitores?**  
  Sí. Crea Dock y barra de menú independientes por pantalla y permite configurar qué módulos quieres activos.

- **¿Oculta la barra al ver YouTube/Netflix o al jugar?**  
  Sí. Detecta pantalla completa por monitor y juegos automáticamente (además de permitir añadir tus propios `.exe` a la lista personalizada).

- **¿Por qué aparecen varias entradas en el selector de compartir pantalla (Google Meet / Chrome)?**  
  MacDock separa el renderizado GPU del área invisible de clics y de cada barra de menú en ventanas Win32 distintas dentro del mismo proceso. Las versiones recientes dejan vacíos los títulos de esas ventanas auxiliares y excluyen las capas invisibles de entrada de la captura (`WDA_EXCLUDEFROMCAPTURE`) para reducir el ruido en el selector.

- **¿Dónde reporto un fallo o sugiero una mejora?**  
  En la pestaña **[Issues](https://github.com/iFrancoPantoja/MacDock-v2/issues)** de este repositorio (puedes pegar capturas con `Ctrl + V`), o directamente desde *Preferencias → Comentarios* dentro de la app.

---

## Compilar desde el código fuente

Requisitos: **Visual Studio 2022 Build Tools** (C++20 x64), **CMake** y **Ninja**.

```powershell
# Compilar MacDock.exe y MacDockIsland.exe en dist\
.\build.ps1 -SkipTests

# Copiar a %LOCALAPPDATA%\MacDockV2\ y relanzar
.\Cambiar-a-MacDock-v2.ps1
```

### Publicar una nueva versión
Actualiza la versión en `CMakeLists.txt`, `src/app/Config.h`, `res/MacDock.rc`, `tools/DynamicIsland/island.rc` y `CHANGELOG.md`, confirma los cambios y sube un tag `v*`:

```powershell
git tag -a vX.Y.Z -m "MacDock vX.Y.Z"
git push origin main
git push origin vX.Y.Z
```

El workflow `.github/workflows/release.yml` compila en `windows-latest`, genera el `.zip` junto con `SHA256SUMS.txt` y publica el Release con las notas extraídas automáticamente de [CHANGELOG.md](CHANGELOG.md).

---

## Créditos y licencia

- Código distribuido bajo licencia **[MIT](LICENSE)**.
- Edición y mantenimiento en español por **Franco Pantoja** ([@iFrancoPantoja](https://github.com/iFrancoPantoja)).
- Avisos y licencias de terceros en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Política de seguridad e integridad en [SECURITY.md](SECURITY.md).
