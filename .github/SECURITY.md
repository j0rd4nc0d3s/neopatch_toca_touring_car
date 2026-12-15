# Security policy

The tools in this repository run on your own PC: `dinput.dll` is loaded inside the game process and `Install-TocaFix.ps1` copies files and creates shortcuts. Please report anything that could harm a user, for example an installer step that does more than the README says, a DLL behaviour that reads or writes outside the game folder, or a problem in the build or release workflows (for example a way to publish a tampered zip).

**How to report:** use the **Report a vulnerability** button on the *Security* tab of this repository (private report). Please do not open a public issue for security problems.

**Verifying a download:** every release has a `SHA256SUMS` file and a signed build-provenance attestation. Check them with `sha256sum -c SHA256SUMS` and `gh attestation verify <zip> --repo j0rd4nc0d3s/neopatch_toca_touring_car`.

Only the latest release and the latest version on `main` are supported.

---

# Política de seguridad

Las herramientas de este repositorio se ejecutan en tu propio PC: `dinput.dll` se carga dentro del proceso del juego e `Install-TocaFix.ps1` copia ficheros y crea accesos directos. Informa de cualquier cosa que pueda perjudicar a un usuario, por ejemplo un paso del instalador que haga más de lo que dice el README, un comportamiento de la DLL que lea o escriba fuera de la carpeta del juego, o un problema en los workflows de compilación o publicación (por ejemplo, una forma de publicar un zip manipulado).

**Cómo informar:** usa el botón **Report a vulnerability** de la pestaña *Security* de este repositorio (informe privado). Por favor, no abras un issue público para problemas de seguridad.

**Verificar una descarga:** cada release incluye un fichero `SHA256SUMS` y una atestación firmada de procedencia de la compilación. Compruébalos con `sha256sum -c SHA256SUMS` y `gh attestation verify <zip> --repo j0rd4nc0d3s/neopatch_toca_touring_car`.

Solo se da soporte a la última release y a la última versión de `main`.
