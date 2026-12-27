# Jails

O Jails inspeciona jails do FreeBSD, suas redes, datasets ZFS, uso de recursos, processos e configurações no Freesbee.

## Visão geral

- **Barra lateral:** lista jails em execução (`jls -n`) junto com jails paradas configuradas em `/etc/jail.conf`, `/etc/jail.conf.d/*.conf`, **Bastille** ou **AppJail**. Filtre por **Todas**, **Ativas** ou **Paradas**, ou busque com `Ctrl+F`.
- **Cards de resumo:** mostram IP / modo VNET, versão do FreeBSD e tipo de jail, além de CPU e memória em tempo real: do `rctl` quando ele pode ser lido (precisa de permissão de administrador), senão a soma dos processos da jail, marcada **(PS)**.
- **Abas:**
  - **Visão geral (`Ctrl+1`):** hostname, caminho raiz, dataset ZFS associado, gerenciador e início automático, pilha IP, `securelevel` e permissões.
  - **Processos (`Ctrl+2`):** processos em execução dentro da jail selecionada (`ps -J <jid>`).
  - **jail.conf (`Ctrl+3`):** visualização somente leitura do bloco de configuração da jail quando legível.

## Acesso ao Terminal e Integração com o Discos

- **Abrir Terminal:** inicia o `freesbee-terminal` executando `doas jexec <jail> /bin/sh` (ou `sudo`) quando configurado pelo usuário. O Jails nunca eleva privilégios por conta própria; a política do seu `doas.conf` ou `sudoers` decide o acesso.
- **Abrir no Discos:** abre o `freesbee-disks` para inspecionar o dataset ZFS e os snapshots da jail.

## Atalhos de Teclado

| Atalho | Ação |
| --- | --- |
| `Ctrl+F` | Filtrar jails |
| `Ctrl+1` | Aba Visão geral |
| `Ctrl+2` | Aba Processos |
| `Ctrl+3` | Aba `jail.conf` |
| `Ctrl+R` / `F5` | Atualizar |
| `F1` | Abrir Ajuda |
| `Ctrl+Q` | Sair |
