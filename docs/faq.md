# Frequently asked questions

## Which Xbox consoles are supported?

Version 1.0.0 was tested successfully on Xbox Series X by the maintainer. Series S has not been independently verified. Xbox One and Microsoft Store installations are not supported targets for this release.

## Do I need Developer Mode?

Yes. Activate Xbox Developer Mode, install through Xbox Device Portal and set UWP Type to Game in Dev Home before launch.

## Is xAI Studio free?

The open-source app is free to download. Local inference needs no AI subscription or per-token API fees. Developer registration, electricity, hardware and optional external services may have separate costs.

## Do I need a powerful PC or internet access?

The Xbox hosts both inference and the interface. Use a phone or computer browser on the same trusted local network. Internet access is needed for model downloads and optional online services.

## Can I install any Hugging Face model?

No. Explore compatible GGUF models through the Model Library. Size, architecture, quantization and context length affect compatibility. Starter models require approximately 5.65 GB of download storage plus working space.

## Is my data private?

Local prompts and results stay on your Xbox. The HTTP server has no authentication: devices with access to it may access the workspace. Use a trusted private LAN, never expose the port to the internet, and remember that optional online connectors communicate with external services.

[Download v1.0.0](https://github.com/ChristopheCONIGLIO/xAIstudio/releases/download/v1.0.0/xAI-Studio-Xbox.zip) · [Installation](install-release.md) · [User guide](using-the-app.md) · [Contact](mailto:christophe.coniglio@gmail.com)
