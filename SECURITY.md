# Política de seguridad · MacDock v2

Gracias por ayudar a mantener **MacDock v2** seguro para todos los usuarios.

## Reportar una vulnerabilidad

Si encuentras un problema de seguridad, **por favor no abras un Issue público** con detalles explotables.  
Usa la pestaña **[Security Advisories](https://github.com/iFrancoPantoja/MacDock-v2/security/advisories/new)** de este repositorio para enviarlo de forma privada al mantenedor (`@iFrancoPantoja`).

Incluye en tu reporte:
- Versión afectada (ej. `v4.3.4`).
- Pasos para reproducir el problema o prueba de concepto mínima.
- Impacto estimado.

## Medidas de seguridad integradas

- **Binarios endurecidos (MSVC x64):** compilados con `/DYNAMICBASE` (ASLR), `/HIGHENTROPYVA`, `/NXCOMPAT` (DEP), `/CETCOMPAT` (Control-flow Enforcement), `/guard:cf` (Control Flow Guard) y CRT estático sin dependencias externas.
- **Almacenamiento seguro de credenciales:** cualquier dato sensible local se cifra con **Windows DPAPI** (`CryptProtectData`), vinculado a la cuenta de usuario de Windows. Si DPAPI falla, no se guarda en texto plano.
- **IPC local restringido:** el Named Pipe entre `MacDock.exe` y `MacDockIsland.exe` aplica un `SECURITY_DESCRIPTOR` limitado exclusivamente al usuario actual.
- **Red y actualizaciones estrictas:** `UpdateChecker` consulta únicamente `https://api.github.com/repos/iFrancoPantoja/MacDock-v2/releases/latest`, bloquea redirecciones `HTTPS → HTTP` y restringe las descargas a los dominios oficiales de GitHub Releases.
- **Validación de entradas:**
  - `AutoStart::SetElevatedEnabled` rechaza rutas de ejecutable con comillas o caracteres de control antes de invocar `schtasks.exe`.
  - `ClipboardService::OpenItem` restringe los enlaces web a esquemas `http://` y `https://` sin caracteres de control.
  - `WallpaperManager::ValidateZipQuota` limita cantidad de archivos, tamaño descomprimido y previene path-traversal al importar archivos `.zip`.

## Verificar la integridad de cada Release

Cada versión en [GitHub Releases](https://github.com/iFrancoPantoja/MacDock-v2/releases) incluye un archivo **`SHA256SUMS.txt`**.  
Para comprobar en PowerShell que tu descarga no fue alterada:

```powershell
Get-FileHash .\MacDock-v4.3.4-Windows-x64.zip -Algorithm SHA256
Get-Content .\SHA256SUMS.txt
```

Compara que ambos hashes SHA-256 coincidan exactamente.

## Aviso de Windows SmartScreen

MacDock v2 es un proyecto open-source independiente que **no cuenta con certificado comercial de firma de código (Authenticode)**. Por ese motivo, Windows SmartScreen puede mostrar el aviso *«Windows protegió su PC / Editor desconocido»* en la primera ejecución.  
Descarga siempre desde [los Releases oficiales de este repositorio](https://github.com/iFrancoPantoja/MacDock-v2/releases) y verifica el hash `SHA256SUMS.txt`.
