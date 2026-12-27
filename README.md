# MacDock v2 · Edición en español

**Autor:** Franco Pantoja ([@iFrancoPantoja](https://github.com/iFrancoPantoja))  
**Plataforma:** Windows 10 / 11 x64  
**Tecnología:** C++20 nativo · Direct2D · DirectComposition (Liquid Glass)  
**Licencia:** MIT

> Dock y barra de menú estilo macOS para Windows x64, completamente en español, ligero y nativo en GPU, con monitor de batería de periféricos, festivos de Colombia, Dynamic Island y actualizaciones directas desde GitHub Releases.

---

## Descarga rápida (usuarios)

No necesitas descargar el código fuente ni ejecutar scripts:

1. Ve a **[GitHub Releases](https://github.com/iFrancoPantoja/MacDock-v2/releases/latest)**.
2. Descarga **`MacDock-v4.3.4-Windows-x64.zip`**.
3. Descomprime la carpeta y ejecuta **`MacDock.exe`**.

> Puedes verificar la integridad de tu descarga comparando su hash con `SHA256SUMS.txt` (ver [SECURITY.md](SECURITY.md)).

---

## Vista previa
Dock superior:

![Barra de menú de MacDock v2 con batería de auriculares cargando y mouse](docs/screenshots/menu-bar.png)

Botones en cada una de las ventanas estilo MAC:

<img width="401" height="77" alt="image" src="https://github.com/user-attachments/assets/cbe145b0-3751-4ccc-a96f-19b0afa373ed" />

Panel de control:

<img width="426" height="529" alt="image" src="https://github.com/user-attachments/assets/bf80b79a-b8c1-4279-bb1e-4e0164fdcae5" />

Dock inferior:

<img width="998" height="147" alt="image" src="https://github.com/user-attachments/assets/b2092480-b62d-47d0-9566-29289fde4814" />

Apps en segundo plano:

<img width="408" height="479" alt="image" src="https://github.com/user-attachments/assets/99e3cbf8-ced7-4e6a-b2ec-b89973d52f06" />

Vista de escritorio completa:

<img width="1919" height="1079" alt="image" src="https://github.com/user-attachments/assets/e7795660-66ae-4c32-b9c9-a051c7bc1c0f" />


---

## Características principales

- **Botones de ventana estilo macOS:** overlay nativo en Direct2D con los 3 círculos (`🔴 🟡 🟢`) sobre las ventanas de Windows (muestreo de color de barra de título, oclusión Z, pausa en juegos/fullscreen y toggle en *Preferencias → Comportamiento*).
- **Dock Liquid Glass nativo:** aceleración por GPU (Direct2D / DirectComposition), magnificación suave, reflejos, separador redimensionable (32–76 DIP) y ocultado inteligente al maximizar ventanas.
- **Barra de menú superior:**
  - Iconos del sistema, bandeja colapsable de apps en segundo plano, Spotlight y Centro de Control.
  - **Batería de periféricos:** muestra en vivo auriculares **Corsair HS80 MAX** y mouse **Glorious** (2.4 GHz, USB o Bluetooth).
  - **Pop-ups estilo macOS:** alertas flotantes superiores al conectar a cargar (`Cargando XX%`), carga completada (`100%`) y batería baja (`≤ 15%`).
  - **Festivos de Colombia:** integrados en el calendario superior (Ley 51 de 1983 / Ley Emiliani).
- **Iconos reales para apps GUI en PowerShell:** ventanas WPF/WinForms (como *Panel de Proyectos*) conservan su propio icono en el Dock.
- **Launchpad (tecla Windows):** búsqueda instantánea, categorías y opción **«Ejecutar como administrador»** (clic derecho o `Ctrl + Shift + Enter`).
- **Dynamic Island (`MacDockIsland.exe`):** cápsula flotante superior para controles multimedia, temporizador de enfoque y bandeja rápida de archivos.
- **Fondos de pantalla 100% locales:** sin servidores externos; importa imágenes (`.jpg`, `.png`, `.webp`) o `.zip` y programa rotación automática.
- **Actualizador integrado:** consulta exclusivamente los Releases de este repositorio.

---

## Reportar errores o sugerencias

Todos los reportes se gestionan desde la pestaña **[Issues](https://github.com/iFrancoPantoja/MacDock-v2/issues)** de este repositorio (puedes pegar capturas con `Ctrl+V`).  
También puedes abrir el formulario prellenado desde **Preferencias → Comentarios** dentro de la app.

---

## Compilar desde el código fuente (desarrolladores)

Requisitos: Visual Studio 2022 Build Tools (C++20), CMake y Ninja.

```powershell
# Compilar MacDock.exe y MacDockIsland.exe
.\build.ps1 -SkipTests

# Instalar en %LOCALAPPDATA%\MacDockV2\ y relanzar
.\Cambiar-a-MacDock-v2.ps1
```

Consulta [CHANGELOG.md](CHANGELOG.md) para ver el historial completo de versiones y [SECURITY.md](SECURITY.md) para reportar vulnerabilidades o verificar hashes SHA-256.

---

## Créditos y licencia

Basado en el proyecto de código abierto **MacDock** bajo licencia [MIT](LICENSE).  
Edición y mantenimiento en español por **Franco Pantoja** (`@iFrancoPantoja`).  
Avisos de componentes de terceros en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
