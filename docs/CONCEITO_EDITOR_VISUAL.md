# Editor visual de efeitos — conceito de produto

## Interface aprovada
O seletor de efeito de tela é um dropdown de famílias (Nenhum, LCD, CRT e futuras famílias). A família ativa apresenta um carrossel horizontal de variantes apenas quando necessário, com setas esquerda/direita, nome e prévia. As paletas DMG permanecem vinculadas ao LCD Brickboy, não são uma paleta global. LCD GBC terá parâmetros próprios. CRT terá curvatura de TV ajustável. A interface deve ser navegável por teclado e controle, com foco visível, poucas opções e controles contextuais. Prévia conceitual não equivale a renderização real; a versão funcional deve preferir prévia do shader real, sem alterar o estado do jogo indevidamente.

## Exemplo de organização
- Efeito de tela: dropdown LCD / CRT / Nenhum.
- LCD DMG: carrossel Original / Verde clássico / Pocket; persistência de imagem, intensidade da grade e sombras; defaults por variante.
- CRT: carrossel de variantes quando houver mais de uma; curvatura (zero = plana), scanlines, máscara RGB/fósforo, brilho compensatório; demais controles após validação.
- LCD GBC: matriz RGB, resposta LCD, cor e persistência; parâmetros a definir com base em referências físicas.
- Restaurar padrões da variante; aplicar/cancelar alterações; persistir parâmetros validados.
- Futuro: frames, overlays e combos nomeados com efeito, variante, parâmetros e demais componentes.

## Referências estéticas e licenças
CRT: https://www.reddit.com/r/MiyooMini/comments/15gq899/i_made_a_crt_overlay/ e https://www.reddit.com/r/MiyooMini/comments/15u78vy/i_made_a_240p_crt_overlay/ . Perfect_CRT (PNG e CFG) é referência visual, não ativo autorizado para redistribuição. Criar implementação independente baseada em características físicas de CRT, sem copiar código ou assets sem licença. Blargg NTSC S-Video é candidato a estudo de sinal, não substituto de CRT; verificar licença antes de incorporar.
LCD GBC: Pixel Transparency é referência exclusivamente estética; integração direta suspensa por ausência de autorização. Desenvolver shader independente, sem copiar código, texturas ou constantes expressivas não licenciadas. Brickboy DMG Apache-2.0 permanece base licenciada.

## Ordem aprovada para implementação
V2.5b: estrutura de parâmetros persistentes, limites, migração, identificação de preset no log e testes.
V2.5c: editor funcional mínimo com dropdown, carrossel DMG, ajustes de ghosting, grade e sombras, preview real quando viável, aplicar/cancelar e restaurar padrões; refinar DMG em hardware.
V2.6: CRT próprio, curvatura, scanlines, máscara RGB e compensação de brilho, integrado ao mesmo editor.
V2.6b: variantes CRT após testes; sinal analógico opcional em etapa posterior.
V2.6c: LCD GBC próprio, inspirado visualmente no Pixel Transparency.
V2.7: frames/overlays.
V2.8: combos.
V2.9: acabamento do editor completo.
Preservar áudio, fallback, desempenho, revisão incremental e testes. Adaptativo suspenso. Antiga detecção Defender ainda pendente de parecer oficial.

## Refinamento aprovado — 30/11/2026
Remover filtragem e balanceamento da interface, preservar implementações internas; escala automática e Sharp Bilinear como política inicial sem shader, Slang controla a própria amostragem. Manter proporção Original/Widescreen, editor e restaurar/voltar. Termos técnicos conhecidos permanecem (Ghosting, Shader, Scanlines, Overlay). Diagnósticos fora do seletor normal, IDs e testes internos preservados. Dropdown com escolha pendente e Esc sem mudar família; setas explícitas, sliders com clique direto e foco, Enter confirma ações, Esc cancela; aplicar/cancelar mantém rascunho isolado. Prévia futura: cena original procedimental animada em loop, sem ROM nem assets de terceiros, renderizada pelo shader real, com histórico isolado do jogo. Não usar amostra de paleta como se fosse prévia real. CRT/GBC somente após editor validado.
