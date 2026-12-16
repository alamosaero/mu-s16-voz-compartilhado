# Colaboração segura

## GitHub

- Repositório privado, com acesso somente aos administradores escolhidos.
- Cada administrador clona o repo, cria uma branch, faz commits e abre Pull Request.
- Não commitar credenciais, dados pessoais, banco de dados, executáveis ou conteúdo proprietário sem autorização/licença para redistribuir.
- Antes de enviar, revisar git status e git diff --cached; conferir que não há .ini, .sql, .bak, logs, chaves, dumps ou arquivos grandes da base.
- Não colocar binários do cliente/servidor no Git. O GitHub bloqueia arquivos regulares acima de 100 MiB; Git LFS tem limites e cotas próprias.

## Acesso ao servidor em execução

GitHub não conecta o outro PC ao servidor MU que roda aqui. Para isso, use uma VPN privada como Tailscale, compartilhe o computador somente com a conta do outro administrador e limite o firewall/serviços aos endereços necessários. O Tailscale ainda não está instalado/configurado neste PC; a tentativa anterior de instalação não foi concluída.

Não abra portas do roteador para o público como atalho. A configuração remota deve ser validada antes de liberar o servidor.

## Cópia/backup

Manter backup separado do banco e da instalação antes de qualquer atualização. O Git versiona código/documentação, não substitui backup consistente do banco nem sincronização de arquivos em uso.
