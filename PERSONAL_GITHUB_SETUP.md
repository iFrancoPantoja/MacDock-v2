# Conectar MacDock v2 a tu repositorio personal de GitHub

Esta guía explica cómo vincular esta edición personal en español a tu propia cuenta de GitHub para respaldar tus cambios y recibir **solo tus propias actualizaciones**.

> **Nota de seguridad:** El comprobador de actualizaciones ya está desconectado de `macdock-win.pages.dev` y del repositorio original chino, sin desactivar fuentes ni módulos internos de renderizado.

---

## Paso 1: Crear tu repositorio en GitHub

1. Entra a https://github.com/new
2. Pon un nombre, por ejemplo: `MacDock-v2`
3. Elige **Public** (si quieres que el actualizador integrado descargue releases sin token) o **Private**.
4. **No** marques "Add a README file" ni `.gitignore`.
5. Haz clic en **Create repository**.

---

## Paso 2: Configurar tu usuario y repositorio en el código

Edita [src/app/PersonalRepoConfig.h](src/app/PersonalRepoConfig.h):

```cpp
inline constexpr wchar_t kGithubOwner[] = L"TU_USUARIO_REAL";
inline constexpr wchar_t kGithubRepo[]  = L"MacDock-v2";
```

Guarda el archivo.

---

## Paso 3: Inicializar Git y subir el proyecto

Abre PowerShell dentro de `C:\Users\xfran\Downloads\MacDock-v2` y ejecuta:

```powershell
.\init_github_repo.ps1
```

El script creará un `.gitignore` (si no existe), iniciará el repositorio local, hará el primer commit, configurará el remoto `origin` y subirá la rama `main`.

---

## Paso 4: Compilar y actualizar el Dock instalado

En PowerShell normal dentro de `C:\Users\xfran\Downloads\MacDock-v2` (el script `build.ps1` carga automáticamente `vcvars64.bat`):

```powershell
cd C:\Users\xfran\Downloads\MacDock-v2
.\build.ps1 -SkipTests
.\Cambiar-a-MacDock-v2.ps1
```

El ejecutable compilado quedará en `dist\MacDock.exe` y `Cambiar-a-MacDock-v2.ps1` cerrará el Dock anterior, copiará el nuevo `MacDock.exe` + `CHANGELOG.md` a `%LOCALAPPDATA%\MacDockV2\` y lo volverá a abrir.

---

## Paso 5: Publicar tus propias actualizaciones (Releases)

Cuando subas una versión nueva (por ejemplo `4.3.2`):

1. Actualiza `kMacDockVersionStr` en `src/app/Config.h` y la primera línea `# MacDock 4.3.2 · Edición personal` en `CHANGELOG.md`.
2. Compila tu instalador o binario (`MacDock-Setup-4.3.2-x64.exe`).
3. En GitHub, ve a **Releases → Draft a new release**.
4. Crea el tag `v4.3.2`, adjunta el archivo `.exe` y publica.
5. Desde **Preferencias → Acerca de y versión → Buscar actualizaciones**, MacDock consultará únicamente `https://api.github.com/repos/TU_USUARIO_REAL/MacDock-v2/releases/latest`.
