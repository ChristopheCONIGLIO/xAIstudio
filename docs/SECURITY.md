# Security

xAI Studio is an early Developer Mode project for trusted local networks.

The embedded HTTP server starts automatically and has no authentication or per-user isolation. Anyone who can reach the port may access stored conversations, images, workflows and inference endpoints. Do not forward it to the internet or use it on a shared/untrusted network.

Use only packages from this repository, verify available SHA-256 checksums, and import models from trusted sources.

Report suspected vulnerabilities privately through the repository's [Security page](https://github.com/ChristopheCONIGLIO/xAIstudio/security) if private reporting is available, or contact the maintainer privately at [christophe.coniglio@gmail.com](mailto:christophe.coniglio@gmail.com) without publishing exploit details. Include the commit/build, console type, and steps to reproduce.

For bugs in the inherited inference engine, reports may be coordinated with [xllama](https://github.com/gianlucamazza/xllama). The original engine notices and licences remain in place.
