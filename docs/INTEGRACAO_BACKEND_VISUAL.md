# Integração Backend + Visual Engine — 11/12/2026

Branch independente: `integration/backend-visual-complete`. Merge direto de:
- Backend: `feature/backend-foundation` — `de2106e7a14cb47d88c2c4c140838ca5c66bc2c9`.
- Visual Engine: `feature/visual-engine` — `ffb841aac8f917153d6aa064969f6fb36de5a640`.

Foram revisados os 19 conflitos de merge e usados como referência os reparos da integração anterior (`df3a2d8`), já submetidos ao CI Windows. A nova branch tem os dois HEADs originais como pais; não altera main, backend, Visual Engine, a integração anterior nem multiplayer.

## Inventário de preservação

| Área | Implementação integrada |
|---|---|
| Registro e carregamento | 14 sistemas; 16 cores principais/alternativos distintos, mais os legados; caminhos absolutos Unicode, seleção persistente, descoberta, ocultação/restauração, ROMs por console e fallback |
| Sessão | Menu rápido, pausa e retomada, fechamento/troca com confirmação e instância única |
| Persistência | SRAM por jogo/core, três slots e miniaturas, estados e backups, preferências de core e layout DS |
| Entrada | Teclado, gamepad, remapeamento, analógicos N64, entradas DS, pulsos rápidos e navegação D-pad |
| Vídeo/áudio | FPS nativo e recuperação limitada de até 3 frames, preservando pausa; negociação AV, mudança de pixel/resolução, OpenGL Libretro, fila limitada, áudio da UI |
| Dashboard | Carrossel e cards 3/5/grade, fallback quando não há cartucho, cabeçalho navegável, sidebar, estilos e wallpapers por console |
| Cartuchos | Artes NES/GB/GBC, editor de cores, materiais, camadas e ajuste das margens |
| Efeitos | Editor LCD DMG/GBC, variantes, prévia interativa, shaders Slang, escala/filtro automático, proporção e fallback |
| Segurança/CI | Gates de ambas as origens, limites de ROM/imagem, verificação de DLL, testes de sessão e segurança, SBOM e hashes |

## Divergências e validação
- O ciclo de sessão do backend permanece como autoridade para pausar/retomar; o relógio da Visual Engine executa frames devidos através dele, sem avançar a partida pausada.
- A seleção de cores usa DLLs instaladas; um sistema sem DLL continua oculto. O cabeçalho indica o total navegável.
- Preservado o carregamento seguro de dependências (diretório explícito do core e System32, sem PATH/CWD).
- O pacote de desenvolvimento contém FCEUmm compilado de fonte fixada; DLLs adicionais devem ser instaladas localmente após triagem. Nenhuma ROM proprietária ou DLL legada foi reincorporada.
- Testes de descoberta dos 14 consoles usam sentinelas apenas para verificar a lista, não execução. Testes reais de NES/GB/GBC passam pelo pipeline de vídeo, shader e agora também sessão, miniaturas e menu rápido. Sonda OpenGL testa framebuffer sintético.
- Testes de execução com todos os demais cores no Windows, desempenho e hardware Switch continuam pendentes. Nenhum resultado de CI equivale a auditoria de segurança ou aprovação do usuário.
