# Fontes do glow RGB

## Arquivos

- glow/GlowVisual.cpp lê as paletas RGB do cliente e disponibiliza ReadGlow para a integração visual.
- glow/LocalGlowModels.h associa identificadores visuais a itens e escreve a paleta usada pelo cliente. Depende dos tipos Item, Field e MuDatabase e das bibliotecas Windows e C++ usadas pela base.

## Integração

A DLL visual foi preparada para Windows x86. Abra o prompt de ferramentas C++ x86 do Visual Studio e compile GlowVisual.cpp como DLL, usando a configuração compatível com o cliente. A exportação ReadGlow usa a convenção stdcall.

O cabeçalho do servidor precisa ser incluído no projeto GameServer em um ponto onde os tipos da base estejam disponíveis. A integração deve chamar VisualId ao resolver a aparência e WritePalette ao atualizar a paleta. A tabela item_glow_rgb precisa existir no banco da instalação.

Os caminhos relativos da paleta em LocalGlowModels.h pressupõem a estrutura original do S16. Ajuste-os para a estrutura da sua instalação. O código da base, a DLL compilada, os arquivos do cliente e o banco não acompanham este repositório.

Antes de alterar a base, guarde uma cópia dos arquivos e do banco. Registre as mudanças em uma branch para revisão.
