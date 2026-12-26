# Fofita — Planejamento atualizado do Visual Engine

Atualizado em 27/11/2026. Documento de planejamento, não declaração de implementação concluída.

## Princípios

- Simplicidade: poucas opções, bons padrões automáticos, sem reproduzir toda a complexidade do RetroArch.
- Preservar a interface aprovada, a nitidez e a proporção original dos consoles.
- Configurações > Vídeo do jogo concentra as opções de emulação; Customização permanece dedicada ao dashboard.
- Modos de proporção fiel: Original do console (padrão; NES 4:3, GBA 3:2, GB/GBC 10:9) e Pixels quadrados (resolução nativa). Não oferecer 4:3 forçado como terceira opção.
- Efeitos opcionais, desligáveis, com fallback simples e sem interferir em áudio, controles ou saves.
- Não expor recursos incompletos nem prometer suporte ao Switch antes de testes reais.

## Roadmap

| Etapa | Entrega | Critério de aceite |
| --- | --- | --- |
| V0 | Correção inicial | Nitidez, menu, persistência e restauração validados pela usuária no build 429f13d. Balanceamento ainda não demonstrou diferença perceptível; proporções precisam ser simplificadas. |
| V1 | Integração experimental | Planejar branch integration/next, incorporar incrementalmente frontend, backend e vídeo estáveis, sem exigir conclusão de todas as funcionalidades e sem alterar main. |
| V2 | Motor de vídeo independente | Separar game_video.c/h, manter duas proporções, avaliar Sharp Bilinear ou alternativa simples para escala fracionária; comparar visualmente com nearest. Evitar opções redundantes. |
| V3 | Frames e overlays | Composição PNG simples, posicionamento correto da tela, opção sem frame e fallback para assets inválidos. |
| V4 | Pipeline de shaders | Avaliar librashader e APIs gráficas, licenças, desempenho e portabilidade. Priorizar poucos efeitos úteis (LCD/CRT); não adicionar dependências sem benefício demonstrado. |
| V5 | Combos visuais | Presets JSON simples agrupando efeitos, paletas, frames e escala, sem duplicar configurações. |
| V6 | DMG Original | Primeiro combo completo de Game Boy clássico, com efeitos opcionais e comparação visual. |
| V7 | Editor visual | Prévia e edição simples de combos; preferências globais, por console e por jogo somente conforme necessidade, evitando complexidade prematura. |

## Integração e dependências

Referências verificadas na revisão anterior: frontend 3f99dc6, backend 60ccdda e visual 429f13d. São pontos históricos, não necessariamente os HEADs atuais.

- Manter feature/ui-next, feature/backend-foundation e feature/visual-engine independentes.
- A integração experimental pode começar antes da conclusão das três frentes, mas não é requisito para continuar o desenvolvimento isolado de vídeo. Verificar HEADs e diferenças antes de criar ou atualizar integration/next.
- Integrar uma frente por vez, resolver conflitos em ui_menu.c, mini_frontend.c, video_audio.c e CI preservando contratos e funcionalidades aprovadas. Não substituir arquivos compartilhados integralmente sem revisão.
- Recursos incompletos ficam indisponíveis ou desativados. Não mesclar na main antes de testes de regressão.
- Validar compilação Windows, navegação, wallpapers, controles, SRAM, savestates, retorno ao menu, proporções e desempenho. Compilação bem-sucedida não equivale a teste visual.
- O menu rápido e outros recursos de backend continuam com seus próprios planos; não são pré-requisitos para experimentar o motor visual isoladamente.

## Próxima entrega mínima

Simplificar proporções para as duas opções aprovadas, migrando a antiga preferência 4:3 forçado para Original do console; verificar o balanceamento em diferentes tamanhos de janela e manter apenas opções com diferença útil. Preservar preferências e restauração. Avaliar a integração experimental separadamente, sem bloquear a evolução do Visual Engine.

## Backlog futuro — preenchimento automático de artes

Implementar após estabilizar a interface e o motor visual, em módulo independente (sugestão: artwork_manager.c/h), com integração ao frontend.

- Fonte: [Libretro Thumbnails](https://github.com/libretro-thumbnails) e https://thumbnails.libretro.com/; mapear IDs dos consoles para os nomes das coleções.
- Priorizar Named_Boxarts; Named_Snaps e Named_Titles são alternativas opcionais (telas de título, não necessariamente logos isolados).
- Preservar artes locais/personalizadas; consultar apenas jogos sem arte, normalizar nomes e comparar região/versão sem substituir por correspondência ambígua.
- Baixar sob demanda, em segundo plano, via HTTPS com validação TLS, timeout, limite de tamanho e validação de PNG; cache local e gravação temporária antes de renomear.
- Atualizar o card sem bloquear o menu; manter placeholder se offline ou sem correspondência. Evitar tentativas repetidas e permitir desativar a busca automática.
- Verificar termos de uso, direitos das imagens e limites do servidor antes de distribuir ou automatizar downloads. Não enviar ROMs.
- Aceite: testar NES, GB e GBC, arte personalizada preservada, cache offline, falhas de rede e nomes ambíguos. Não é pré-requisito dos shaders.

## Checklist de implementação dos shaders (V2–V6)

1. Corrigir serrilhamento da UI separadamente; manter filtragem do jogo independente.
2. Isolar game_video.c/h: entrada do frame libretro, proporção, escala, viewport e composição.
3. Validar nearest e escala inteira/fracionária; avaliar Sharp Bilinear sem multiplicar opções.
4. Avaliar backend GPU compatível com SDL2 (OpenGL no Windows como candidato) e librashader; verificar licenças, integração e caminho futuro para Switch. SDL_Renderer sozinho não oferece pipeline de shaders arbitrários.
5. Criar pipeline mínimo: upload da textura, compilação de shader, uniforms de resolução de entrada/saída e tempo quando necessário, renderização e fallback sem efeito. Gerenciar recursos ao redimensionar/trocar jogo.
6. Implementar LCD leve (grade de pixels e contraste), depois CRT simples (scanlines e máscara opcional); paleta DMG e ghosting leve como efeitos opcionais, este último exige histórico de frames. Evitar curvatura/bloom e multipass complexo inicialmente.
7. Compor frame PNG/overlay após efeito do jogo, sem aplicar shader à interface; manter proporção e área útil.
8. Expor poucos presets: Desligado (padrão), LCD, CRT; persistir preferências e restaurar padrões. Combo DMG Original após validação, com JSON simples.
9. Testar NES/GB/GBC, escala 720p/1080p e fracionária, troca de jogo, retorno ao menu, FPS/latência, falha de shader e fallback. Switch exige validação em hardware real.

## Direção visual aprovada — poucos shaders, bons shaders (27/11/2026)

Referências visuais fornecidas: fotos e capturas de LCD DMG com grade perceptível e paleta amarelo-esverdeada, GBC com pixels translúcidos e CRT com máscara visível, scanlines e vidro curvado. São **referências de resultado**, não prova de que os shaders já funcionem no Fofita.

### Presets selecionados por família de consoles

| Família | Preset recomendado | Referência técnica | Comportamento pretendido |
| --- | --- | --- | --- |
| GB / Game Boy DMG | **DMG Clássico** | [kathoc/brickboy-dmg-shader](https://github.com/kathoc/brickboy-dmg-shader) | LCD passivo, matriz de pixels, persistência discreta e paleta amarelo-esverdeada/verde-oliva inspirada nas imagens enviadas |
| GBC / Game Boy Color | **GBC Pixel Transparency** | [mattakins/Pixel_Transparency](https://github.com/mattakins/Pixel_Transparency/releases) | Grade LCD e pixel transparency; não somar automaticamente outro shader LCD, pois a versão 3.0 já integra a grade |
| GBA e outros portáteis de LCD | **LCD Limpo** | Efeito leve a definir/testar | Grade discreta e cores preservadas; não aplicar paleta monocromática DMG nem transparência GBC indistintamente |
| NES, SNES, Mega Drive, Master System e sistemas de TV equivalentes | **CRT Clássico** | Shader CRT a avaliar e validar | Scanlines e máscara/subpixels equilibradas, com **curvatura suave nos cantos opcional**; evitar deformação excessiva |
| Sistemas sem perfil validado | **Desligado / imagem nítida** | Renderização base | Não aplicar efeito inadequado por suposição |

A indicação automática depende do console efetivamente identificado. A preferência manual do usuário prevalece. Não pressupor CRT para consoles portáteis ou DMG para todos os LCDs no modo automático. A família do console é apenas recomendação: permitir seleção manual de qualquer preset em qualquer console/jogo, desde que tecnicamente compatível.

### Paleta DMG de referência

- Meta visual: amarelo-esverdeado quente no fundo, verde-oliva profundo nos pixels escuros, quatro níveis distinguíveis; **não** adotar automaticamente o verde-menta claro da segunda referência.
- Extrair uma primeira paleta aproximada das referências fornecidas apenas para prototipagem; a captura/fotografia pode ter iluminação e correção de cor, portanto não tratá-la como medição de hardware.
- Usar o sistema de correção/paleta do shader DMG onde possível; evitar duas colorizações conflitantes (core + shader). Comparar em jogos claros, escuros e com movimentação.
- Manter grade e ghosting moderados para preservar legibilidade; intensidade fina somente se testes mostrarem necessidade.

### Três paletas DMG selecionáveis

Propostas iniciais, sujeitas a validação visual, com quatro tonalidades cada:
- DMG Original: #D5CD49, #A2AB38, #586B25, #263C16.
- Verde clássico: #C4E58B, #8CB85D, #487844, #183C25.
- Pocket: #DCE5E3, #A3B2B4, #637378, #20292F (monocromático frio inspirado na referência fotográfica enviada; valores aproximados).

Permitir paleta DMG em outros consoles por escolha explícita, com conversão de luminância quando necessária. Não limitar efeitos por ID de console. Manter recomendação automática e escolha manual independente; oferecer paleta original/sem conversão quando aplicável.

### CRT com vidro curvado

- Preset base: CRT nítido, scanlines moderadas, máscara/subpixels finos, brilho e contraste preservados.
- Controle simples específico do preset CRT: **Tela curva: desligada (padrão) / ligada**. Quando ligada, curvatura geométrica sutil com cantos arredondados, vinheta leve e margens seguras; não cortar HUD, placares ou legendas.
- Evitar incluir uma moldura PNG obrigatória; permitir combinação futura com frames/overlays sem duplicar bordas.
- Testar especialmente a legibilidade de textos e a escala em 720p/1080p, além do custo de GPU.

### Menu enxuto

Manter em **Configurações > Vídeo do jogo** (não em Customização do dashboard):

- **Visual:** Automático por console / Desligado / DMG Clássico / GBC Pixel Transparency / LCD Limpo / CRT Clássico (expor apenas presets implementados e validados, independentemente do console).
- A escolha automática oferece DMG Clássico para GB, Pixel Transparency para GBC, LCD Limpo para GBA e CRT Clássico para consoles de TV **apenas depois de cada preset ser validado**; enquanto isso, fallback sem shader.
- **Tela curva:** opção contextual dentro do CRT, desligada inicialmente.
- Conservar Original do console e Pixels quadrados; investigar widescreen adaptativo e aprimorado, sem esticamento convencional. Não multiplicar filtros, paletas e efeitos independentes no menu principal.
- Persistir preferência global e, quando necessário, exceção por console; preservar preferência manual, restaurar padrões e impedir apenas efeitos tecnicamente incompatíveis, nunca restringir por família de console.

### Dependências, licença e limites

- Os dois projetos de referência fornecem shaders para RetroArch; **não são plugins instaláveis diretamente no SDL_Renderer atual**. Avaliar suporte a presets Slang multipass (librashader ou integração gráfica equivalente), texturas auxiliares, histórico de frames, framebuffer float, desempenho e restauração de contexto.
- O repositório brickboy-dmg-shader declara licença **Apache-2.0**; permite uso, modificação e redistribuição inclusive comercial; incluir licença, preservar avisos aplicáveis, indicar arquivos modificados e reproduzir avisos NOTICE quando existentes. Não exige relicenciar todo o Fofita.
- O repositório Pixel_Transparency declara autoria/copyright e publica versões Slang e GLSL. **Não foi identificada uma licença de redistribuição explícita na consulta**: confirmar autorização/licença antes de copiar, modificar ou embutir arquivos no Fofita. Até lá, manter apenas link/referência e protótipo próprio ou integração autorizada.
- A versão 3.0 de Pixel Transparency integra a grade LCD em seu próprio pipeline; a implementação GLSL antiga não acompanha integralmente a versão 3.0. Movimentação por giroscópio é opcional e não presumida em Windows/Switch.
- Testar no Windows primeiro, sem prometer compatibilidade no Switch antes de medições e validação em hardware.
- Ordem de trabalho: corrigir serrilhamento da UI; consolidar game_video.c/h; validar pipeline GPU/Slang; **DMG Clássico**; **GBC Pixel Transparency** (condicionado a licença/integração); **CRT Clássico + tela curva**; LCD Limpo; presets automáticos; combos JSON e overlays.

### Critérios de aceite

1. GB mostra cores DMG quentes/oliva e grade legível sem borrar os sprites; comparação lado a lado com imagem sem filtro.
2. GBC exibe efeito distinto no modo automático e não recebe paleta DMG salvo escolha manual; nenhum shader LCD duplicado. Testar seleção cruzada de presets entre consoles.
3. CRT oferece tela normal ou curva sem recortar elementos da interface do jogo.
4. O mesmo jogo funciona com filtros desligados; troca de console/restauração de configuração não deixa efeitos residuais.
5. Desempenho, shaders quebrados, falta de GPU compatível e falha de carregamento resultam em fallback seguro.
6. A UI do dashboard não recebe os shaders de jogo; telas, ícones e frames são tratados separadamente.

## V7 — Editor de combos visuais (conceito aprovado)

Seguir o protótipo apresentado anteriormente e confirmado pela usuária em 27/11/2026: prévia no topo, nome do combo, console de referência, paleta, efeito de tela, frame, overlay e controles de intensidade.

- Modo simples: selecionar preset pronto, automático ou desligado; aplicar e restaurar padrões.
- Modo avançado: criar/editar combo, escolher nome, console de referência (opcional, não restringe aplicação), paleta, shader, frame e overlay; mostrar apenas parâmetros relevantes ao efeito selecionado (grade LCD, persistência, scanlines, máscara, curvatura etc.).
- Prévia em tempo real usando o pipeline real quando disponível; antes disso, identificar qualquer prévia ilustrativa como tal.
- Ambos os modos usam a mesma estrutura de configuração JSON versionada; presets originais preservados, combos personalizados editáveis, duplicáveis e removíveis.
- Permitir aplicar qualquer combo a qualquer console/jogo tecnicamente compatível; recomendação automática não é restrição.
- Oferecer salvar, aplicar, cancelar e restaurar; não alterar preferências definitivas ao experimentar a prévia.
- Implementar após estabilizar pipeline de shaders, frames e primeiros presets; não expor controles sem efeito funcional.
- Validar desempenho, fallback, persistência, troca de console e navegação por teclado, controle e mouse.

### Filtro de recursos no editor de combos

O seletor de console de referência funciona como filtro de catálogo, não como restrição de aplicação. Ao escolher GB, GBC, GBA, NES ou outro console, apresentar paletas, shaders, frames e overlays coerentes com a família selecionada. A opção Todos exibe o catálogo completo. Preservar escolhas existentes ao trocar o filtro; não substituir silenciosamente componentes do combo. Se uma escolha estiver fora do filtro, mantê-la identificada como selecionada. Frames e overlays são recursos independentes, com opção Nenhum. Paleta Pocket revisada para monocromático frio, inspirada na foto enviada, mantendo quatro tonalidades e três paletas especiais no total.

## Complemento — tela cheia e frames minimalistas (27/11/2026)

- Consenso: frames inspirados apenas na moldura física da tela, não na carcaça com controles. Priorizar GB, GBC e GBA; posteriormente molduras inspiradas em televisões CRT para consoles de mesa. Aproveitar margens da tela 16:9 do Switch, preservar área útil e proporção, permitir desativar frame e overlay separadamente. GBA pode usar logotipo inferior; GB/GBC podem usar logotipo lateral e indicador de energia, conforme referências fornecidas. Testar 720p/1080p.
- Decisão revisada: Original do console (padrão), Pixels quadrados, Widescreen adaptativo (16:9 não linear) e Widescreen aprimorado/nativo quando core e jogo suportarem. Excluir esticamento convencional e 4:3 forçado. Frames devem ser desativados ou adaptados quando não houver margem livre, sem cobrir conteúdo.
- Investigar widescreen aprimorado por core/jogo, distinto do esticamento do frontend. Priorizar suporte nativo quando disponível; para SNES avaliar bsnes-hd beta, Mode 7 e configurações/patches específicos por jogo. Não alterar ROM original automaticamente. Não prometer compatibilidade universal ou desempenho no Switch.
- Avaliar escala não linear como alternativa experimental, mantendo centro menos distorcido à custa das laterais; não confundir com expansão real do campo de visão. Sharp Bilinear melhora amostragem, não corrige geometria.
- Se widescreen aprimorado não estiver disponível, manter proporção original ou oferecer widescreen adaptativo por escolha explícita; nunca esticamento convencional. Preservar preferências por jogo/console quando implementadas.
- Referências consultadas: [Retro Game Corps — Widescreen SNES Guide](https://retrogamecorps.com/2023/02/22/widescreen-snes-guide/) e [RetroArch Emu — Aspect Ratio and Screen Fill](https://retroarchemu.gitlab.io/how-can-i-get-the-game-to-fill-the-screen-and-play-in-169-in-retroarch/). O primeiro descreve suporte específico de bsnes-hd e ressalvas de desempenho/compatibilidade; o segundo é referência geral, não documentação oficial de capacidades de cores.
- Aceite: comparar geometria original e 16:9, legibilidade, ausência de recorte, interação com shaders/frames, fallback e desempenho. Recursos ainda não implementados.

## Decisão sobre widescreen

Aprovadas todas as alternativas exceto esticamento convencional. Widescreen adaptativo é responsabilidade do motor visual; widescreen aprimorado depende das capacidades do core e, quando necessário, da ROM/patch específico. Não anunciar suporte nativo sem validação. Desabilitar opção aprimorada quando indisponível, com fallback para proporção original. Não modificar ROMs automaticamente.

## Escopo final inicial e sequência de implementação

Decisão mais recente: somente um overlay especial, Sombra LCD, além de Nenhum. Reproduzir sombra interna nas bordas do painel DMG conforme referência enviada em 27/11/2026. Avaliar primeiro o air-gap drop shadow do Brickboy; se suficiente, expor seu parâmetro sem duplicar a sombra com PNG. Caso necessário, criar camada independente ajustada à abertura da tela. Não adicionar reflexos, sujeira ou outros overlays até novas referências aprovadas. Catálogo dos demais consoles inicialmente oferece Nenhum; filtro Todos permite escolha manual quando tecnicamente compatível. Esta decisão substitui sugestões anteriores de overlays adicionais.

Sequência de builds pequenas:
1. V2.0: verificar HEAD e integração atual; reproduzir serrilhamento da sidebar e frames, corrigir isoladamente, validar regressões em 720p/1080p e escala fracionária.
2. V2.1: separar game_video.c/h, manter comportamento atual, testar NES/GB/GBC, áudio, controles, retorno ao menu e preferências.
3. V2.2: protótipo GPU/Slang, avaliar librashader e alternativas, licenças, dependências Windows, caminho Switch; primeiro shader passthrough e fallback.
4. V2.3: Sharp Bilinear e widescreen adaptativo não linear; preservar original e pixels quadrados, sem esticamento convencional. Widescreen aprimorado somente com suporte comprovado do core/jogo.
5. V4.1: DMG Brickboy, três paletas especiais (DMG Original, Verde clássico, Pocket frio), cores originais, grade, persistência e sombra LCD opcional.
6. V4.2: Pixel Transparency condicionado à licença; LCD Limpo; CRT Clássico com curvatura opcional. Validar cada preset separadamente.
7. V3/V5: frames minimalistas GB/GBC/GBA e depois CRT, composição e presets JSON; sem reduzir área útil desnecessariamente.
8. V7: editor simples/avançado com prévia real, filtro de catálogo por console e Todos, escolhas cruzadas, salvar/aplicar/cancelar e persistência.
9. Validação integrada Windows e posteriormente Switch real. Busca automática de artes permanece no backlog independente.

Não avançar uma etapa que introduza regressão sem correção ou fallback. Cada entrega deve indicar commit, build, testes automatizados e checklist manual. A ordem acima prevalece sobre a numeração histórica do roadmap quando houver divergência.

## Documentos relacionados

- [Plano do frontend e integração Git](https://github.com/tupinikitten/Fofita/blob/feature/ui-views-linux-preview/docs/PLANO_FRONTEND_E_INTEGRACAO_GIT.md)
- [Plano do backend e segurança](https://github.com/tupinikitten/Fofita/blob/feature/ui-views-linux-preview/docs/PLANO_BACKEND_E_SEGURANCA.md)
- [Savestates B2.2](https://github.com/tupinikitten/Fofita/blob/feature/backend-foundation/docs/B2_2_SAVESTATES.md)
- [Wallpapers](https://github.com/tupinikitten/Fofita/blob/feature/ui-next/ui/wallpapers/README.md)

## V2.1 — início da fundação

Serrilhamento corrigido conforme retorno da usuária. Adiar normalização do tamanho visual dos ícones de fontes diferentes de 512x512 para o frontend. Extração do processamento de frames, textura, escala e proporção para game_video.c/h; manter SDL_Renderer e comportamento atual. Compilação e testes manuais pendentes.

### Validação V2.1

Build cdafdf7: testes manuais aprovados pela usuária em 27/11/2026, incluindo redimensionamento. CI: success. Próxima etapa: V2.2, avaliação e protótipo do pipeline de shaders, preservando fallback SDL.

### V2.2a — protótipo GPU

Passagem GLSL 1.20 passthrough em contexto OpenGL separado, opt-in FOFITA_SHADER_TEST=1, retorno ao SDL em falha. Readback síncrono apenas para prova de conceito, não arquitetura final. Librashader/Slang e Switch ainda não integrados. Validar compilação e execução antes de avançar.

### Validação V2.2a

Testes manuais aprovados em 27/11/2026 com FOFITA_SHADER_TEST=1 e quatro mensagens de inicialização GPU passthrough. CI: success. Próximo: controle de shader no menu e avaliação librashader/Slang. Fallback em falha ainda não testado explicitamente; Switch e desempenho não validados.

### V2.2b — seleção pelo menu

Configurações > Video: Shader Nenhum/Passthrough (teste), persistência video_shader em fofita_menu.cfg, restaurar padrões desativa. Menu substitui variável de ambiente. Fallback mantém log existente; aviso visual de falha e teste forçado pendentes. Sem alteração de efeitos ou integração Slang nesta build.

### Validação V2.2b

Testes manuais aprovados pela usuária em 27/11/2026. Renomear entrada Video para Configurações de vídeo conforme solicitado.

### V2.2c.1 — compatibilidade OpenGL moderna

V2.2b e novo nome aprovados. Avaliada documentação oficial librashader v0.12.1: OpenGL 3.3+ e API C com loader dinâmico; release consultada sem assets. Primeiro testar contexto core 3.3 independente, registrar versão real e manter passthrough 2.1. Próximos: verificar licença e distribuição/build fixado, integrar API C e preset de teste; renderizar na resolução de saída, medir readback e avaliar Switch separadamente. Nenhuma DLL externa incluída nesta etapa.

### Validação V2.2c.1 e automação de testes

27/11/2026: usuária confirmou três inicializações com OpenGL 3.3 compatível e passthrough ativo. CI b443920 concluída com sucesso. Exibição do nome Configurações de vídeo não reconfirmada explicitamente nesta mensagem.

Diretriz aprovada: automatizar regressões progressivamente no GitHub Actions. Priorizar testes unitários de escala/proporção, conversão de pixels, configuração e fallback injetado; depois smoke tests de cores com ROMs livres/licenciadas e comparação de frames com tolerância. Separar testes sem GPU dos que exigem driver/contexto real; não presumir GPU física no runner hospedado. Manter avaliação estética, controles e desempenho em hardware real como testes manuais. Iniciar infraestrutura de testes junto às próximas entregas, sem bloquear integração Slang por uma suíte completa.

### V2.2c.2a — loader opcional

Nome do menu reconfirmado. Loader SDL verifica DLL ao lado do executável, ABI 2/API 5 conforme header oficial v0.12.0. Release x64 disponível em https://github.com/SnowflakePowered/librashader/releases/tag/librashader-v0.12.0 ; SHA256 521fe0f364bfa705883f9e99fb1733a3a24f0f403bcc5591b6b78f6cff289183. Empacotamento adiado até verificar licenças MPL/GPL e componentes do binário. Sem execução Slang ainda. Ausência da DLL mantém passthrough.

## V2.2c.2 e V2.2c.3 — execução Slang pelo librashader (28/11/2026)

**Estado: implementado e validado por testes automatizados no CI. Pendente: validação manual em GPU real.**

### Implementado

- `slang_backend.c/h`: API C do librashader 0.12.0 (ABI 2, API 5), carregada em tempo de execução pela pasta do executável. ABI/API são conferidas antes de resolver o restante.
- `shader_manager.c/h`: contexto OpenGL 3.3 core em janela oculta, separado do SDL_Renderer; o contexto anterior é restaurado. O preset é renderizado na resolução do retângulo do jogo na tela e volta por `glReadPixels` (síncrono) para uma textura SDL. Não se aplica à interface.
- `game_video.c`: guarda uma cópia do último frame; refaz a saída em frame novo ou mudança de tamanho; reutiliza em frames repetidos. A imagem sem efeito permanece atualizada como fallback.
- Preset próprio de duas passagens em `shaders/fofita_teste/` (tom quente + grade por pixel), sem código de terceiros. É um preset de **teste**, não um dos visuais do roadmap.
- Menu: **Configurações > Configurações de vídeo > Shader**: Nenhum / Passthrough (teste) / Slang (teste), persistido em `video_shader`; mostra "falhou" e um aviso ao voltar ao menu. Diagnóstico em `fofita_shader.log`.
- `video_math.c` e `video_config.c`: proporção, conversão de pixels e configuração isoladas para testes.
- Correção: o botão fechar da janela principal encerra o app mesmo com a janela oculta do shader (no SDL2 clássico, `SDL_QUIT` só é enviado quando a última janela fecha; o sdl2-compat atual não conta janelas ocultas).

### Dependência e licença

- O binário oficial 0.12.0 para Windows x64 (zip SHA-256 `521fe0f364bfa705883f9e99fb1733a3a24f0f403bcc5591b6b78f6cff289183`) **não é usado**: importa `D3DX9_43.dll`, `MSVCP140.dll` e `VCRUNTIME140*.dll` e não carregou no runner Windows.
- O CI compila a biblioteca do commit `87e8a97b50516d997defeaa168173dcd185d4022`, com `Cargo.lock` travado, Rust 1.93.0, somente runtime OpenGL e CRT estático (`tools/compilar_librashader.sh`). A integridade é garantida pelo commit e pelo lockfile; a DLL compilada não tem hash fixado. A DLL resultante importa apenas bibliotecas do Windows.
- Redistribuição sob MPL-2.0; header sob MIT (idêntico ao da tag). O pacote leva `licenses/librashader/` (licença, origem do código e avisos de terceiros gerados do `Cargo.lock`: 132 pacotes; a geração falha se algum só permitir GPL/LGPL/AGPL pela expressão declarada ou não declarar licença). Isso é uma verificação automatizada de metadados, não uma revisão jurídica.

### Resultados automatizados (run 46146800926, commit 6a241a9)

| Teste | Ambiente | Resultado |
| --- | --- | --- |
| `test_unit`: proporção, configuração, conversão de pixels, falhas do carregador (ausente, corrompida, ABI errada, símbolo ausente) | Linux (ASan/UBSan) e Windows | 56/56 em cada |
| `test_gpu`: Slang pixel a pixel, formatos RGB555/RGB565/XRGB8888, redimensionamento, mudança de resolução, preset ausente/inválido/com erro de compilação, recuperação, passthrough | Windows; SDL_Renderer software, OpenGL, Direct3D 11 e Direct3D 9 | 85/85 em cada |
| `test_core`: núcleo real, sem shader, Slang em duas sessões e passthrough | NES (fceumm do repositório), GB e GBC (gambatte `b14881d`, compilado só para teste) | 17/17 em cada |
| `test_core` NES com o app em pasta com espaços e acentos | Windows | 17/17 |
| `test_menu`: navegação por teclado até o Shader, persistência, reabertura e restaurar padrões | Windows | 32/32 |
| Abertura do `Fofita.exe` do pacote com PATH sem MSYS2 | Windows | permaneceu aberto 8 s |

### Limites desta validação

- O OpenGL do CI é o Mesa llvmpipe (CPU). Não houve teste em GPU física nem medida de desempenho representativa; os tempos do log do CI não servem como referência.
- Não automatizados: mouse e controle no menu, áudio, entrada durante o jogo, SRAM/savestates, jogos comerciais, estética e 720p/1080p em monitor real. O teste de abertura não navega pelo app.
- O readback síncrono na resolução de saída pode custar desempenho, sobretudo em telas grandes. Após 600 quadros o `fofita_shader.log` registra a média por quadro; medir em hardware real antes de adicionar efeitos mais pesados.
- Falha de carregamento tem fallback testado. Travamento ou perda de contexto do driver durante o jogo não foi testado.
- Apenas Windows x64. **Switch não validado**: a abordagem (DLL Rust, OpenGL de desktop 3.3, janela oculta e readback) precisa ser reavaliada antes de qualquer promessa.
- O pacote não distribui o núcleo de GB/GBC; é preciso `cores/gambatte_libretro.dll` local.

### Pendências fora do escopo desta etapa

- O pacote já distribuía `cores/fceumm_libretro.dll` e DLLs do MSYS2 sem avisos de licença correspondentes; há também DLLs versionadas na raiz do repositório. Revisar antes de qualquer distribuição pública.

### Próximo passo

Após o checklist manual em GPU real (incluindo a média por quadro do log): V2.3, Sharp Bilinear e widescreen adaptativo. Sharp Bilinear pode ser um preset próprio no pipeline já validado, com alternativa sem GPU a avaliar.

## V2.2c.3 — correção da grade em escala fracionária (28/11/2026)

Validação manual inicial **não aprovada visualmente**: capturas da usuária mostram faixas, moiré e irregularidade da grade ao redimensionar. O preset usava limiar binário em coordenadas de texel; os testes anteriores privilegiavam escalas inteiras. Substituído por integração da cobertura da faixa escura por pixel de saída, usando SourceSize/OutputSize, mantendo cor, proporção e fallback. Referência CPU por interseção geométrica e testes de fundo branco em dimensões fracionárias, anisotrópicas e redução; atualizadas as expectativas de imagem dos testes existentes. A correção ainda exige CI e confirmação em GPU real; não concluir que toda irregularidade (inclusive possível artefato temporal/driver) desapareceu. V2.3 permanece posterior à validação.

### Validação da correção de grade

CI 46152880915 aprovado; usuária confirmou grade Slang uniforme. Métricas de desempenho em GPU física não recebidas. Usuária informou ter aberto issue para solicitar licença do Pixel Transparency; redistribuição continua bloqueada até autorização explícita.

## V2.3a — Sharp Bilinear

Opção Filtragem > Sharp Bilinear (valor 2; preserva Nitida=0 e Suave=1). Duas passagens SDL: nearest para textura intermediária de escala inteira por eixo e linear até o destino. Escala inteira usa nearest diretamente; escalas pequenas usam linear. Sem novas dependências ou readback; fallback nearest se alvo intermediário indisponível. Shader Slang ativo tem precedência nesta etapa, sem composição dos filtros; se Slang falhar, aplica-se filtro escolhido ao frame original. Testes de configuração e imagem em escala inteira e fracionária adicionados. CI e validação visual pendentes. Widescreen adaptativo fica em V2.3b.

## V2.3a — revisão de segurança após detecção do Defender

Build 46161532548 (3c0c8f9): CI aprovado, porém usuária relatou Behavior:Win32/DefenseEvasion.A!ml em Fofita.exe. Comparação estática dos ZIPs originais 15270127196 e 15266781185: SHA-256 dos ZIPs coincide com metadados do GitHub e somente Fofita.exe difere por conteúdo; DLLs e assets idênticos. SHA-256 do EXE detectado (artefato oficial): c7e74963d7ceb60b57e09b2fb081a4ad12452cdb8155f1f54d7b3c5600a8f4f8; anterior: 622c3ba6186f3dc8d9bebd2090fe57faabdcfe08e11f9e510e04d1ad89a90520. Importações LoadLibraryA/GetProcAddress/VirtualProtect já existiam na versão anterior; não comprovam causa da detecção. Revisão localizada encontrou validação insuficiente de dimensões/pitch e ausência de recriação da textura na mudança de formato sem mudança de resolução; corrigidos e adicionados testes. CI passa a registrar hashes e versões dos pacotes. Nenhuma alteração feita para contornar antivírus. Causa e segurança do binário não confirmadas; manter distribuição/execução local suspensas até análise oficial do artefato original pela Microsoft. CI da correção pendente; novos efeitos adiados.

## Rotina permanente de revisão (28/11/2026)

Adotar [ROTINA_REVISAO.md](ROTINA_REVISAO.md) em toda implementação. CI 46172532196 aprovado; usuária relatou que a build corrigida funcionou sem o bloqueio anterior e Sharp Bilinear parece OK, sem diferença perceptível no cenário testado. Validação visual preliminar, não confirmação de ganho de qualidade. Detecção anterior ainda sem parecer da Microsoft; desenvolvimento isolado pode continuar, distribuição pública permanece condicionada à investigação.

## V2.3b — Widescreen adaptativo experimental

Terceira opção de proporção (valor persistido 3; valor legado 2 ainda migra para Original). Expansão horizontal não linear até 16:9, sem recorte nem novo campo de visão; centro preserva escala horizontal original, laterais absorvem a expansão progressivamente. Janela estreita mantém proporção original; telas ultralargas mantêm margens. Implementação por malha SDL_RenderGeometry com 64 segmentos, sem DLL adicional ou leitura GPU. Slang e Sharp Bilinear usam proporção original nesta primeira etapa para evitar composição incompatível; menu identifica a limitação. Fallback original se geometria indisponível/falhar. Balanceamento de escala vertical preservado. Testes de geometria, migração, persistência e renderização adicionados. Validação CI e visual pendentes; não é widescreen nativo. Revisão incremental: limites da malha fixos, coordenadas normalizadas, sem alocação dinâmica ou novas dependências; conferir regressões e desempenho em hardware.

## V2.3c — composição e refinamento adaptativo (28/11/2026)

Usuária confirmou que adaptativo funciona em Zelda/NES após desligar Sharp Bilinear. Corrigida a exclusão mútua: preparar textura Sharp (nearest inteiro e linear na saída), ou saída Slang, antes da geometria adaptativa. Slang continua controlando sua própria amostragem quando ativo; menu explicita essa precedência, e não promete aplicar Sharp simultaneamente ao shader. Na ausência/falha de Slang, usa filtro escolhido. Curva adaptativa agora mistura 75% cúbica e 25% quíntica na parcela de expansão, preservando mais o centro, com compromisso de maior deformação nas bordas; ajuste experimental, sem novo controle ou dependência. Testes exigem conteúdo nas laterais e centro para Nítida, Suave, Sharp e Slang; não apenas registram cor. Revisão incremental: malha fixa, reaproveitamento de textura, restauração de alvo verificada, sem novos acessos a arquivos/rede. CI e avaliação visual/medição de desempenho pendentes. Detecção anterior do Defender permanece sem parecer oficial. Main intacta.

## V2.3d — comparação experimental de widescreen

CI 46184620561 aprovado. Decisão revisada pela usuária: testar convencional e adaptativo lado a lado, sem compromisso de manter ambos no menu definitivo. Original permanece padrão; pixels quadrados preservados durante o teste. Convencional (valor 4; legado 2 continua migrando para Original) utiliza o mesmo retângulo ampliado até 16:9, mas com escala horizontal uniforme via SDL_RenderCopy. Ambos respeitam balanceamento e compõem com filtros e Slang (amostragem própria do shader). Testes de laterais/centro com Nítida, Suave, Sharp e Slang, além de persistência/migração. Revisão incremental: sem novas dependências, alocações explícitas, arquivos ou rede; limites existentes reaproveitados. CI e comparação visual pendentes. Decidir catálogo mínimo após testes em NES e GB/GBC; não confundir nenhum modo com widescreen nativo. Pendência Defender anterior permanece.

## V2.4a — prioridade de estabilidade (28/11/2026)

Validação V2.3d reprovada: usuária relata deformação excessiva adaptativa, áudio arrastado com shaders e pixels/áreas inconsistentes em ambos widescreens. Suspender novos presets; adaptativo candidato a retirada após estabilização, sem decisão final. Revisão confirmou espera fixa de 16 ms além do processamento e VSync, e áudio fixo 44100 sem consultar timing do core. Implementado relógio monotônico com FPS de retro_get_system_av_info, recuperação limitada a três frames por iteração e renderização do último frame; desativação de VSync durante jogo quando suportada; conversão de taxa de áudio para 44100 e limite de backlog. Testes unitários do relógio adicionados. Sem dependências novas. Ainda não resolve gargalo de readback síncrono nem confirma origem dos artefatos visuais; medir log e revisar composição em V2.4b/c. CI e áudio em hardware pendentes. Main intacta; detecção Defender anterior sem parecer oficial.

## V2.4b — primeira otimização e diagnóstico gráfico

CI 46200534291 aprovado e usuária confirmou áudio normal. Preservar temporização. Separados buffers de entrada/saída GL (evita reservar resolução final duas vezes). Normalizado estado de transferência de pixels GL antes de upload/readback (PBO zero, row length e skips zero); leitura explícita do attachment. Preset estático de teste reutiliza resultado se todos os pixels/formato/dimensões forem idênticos; não generalizar a shaders temporais. Testes de cobertura integral de fundo branco nos dois widescreens em três frames. Revisão de limites e liberação de buffers, sem dependências novas. Readback síncrono ainda existe; ganhos reais e causa de artefatos não confirmados. CI e validação hardware pendentes; não avançar novos efeitos. Adaptativo segue apenas para diagnóstico, candidato a retirada. Pendência Defender mantém bloqueio de distribuição pública.

## Decisões de 29/11/2026 — refinamento e revisão transversal

Usuária confirmou melhora geral na V2.4b, mas menor uniformidade no adaptativo. Log AMD Radeon OpenGL 3.3: médias de 2,82–2,89 ms em 1280x720; em 960x720, 2,45–3,28 ms (blocos de 600 amostras). Não mede FPS total nem garante desempenho no Switch. Antes de descartar adaptativo, testar uma curva equilibrada com menor variação da escala horizontal, aceitando alguma deformação central; investigar aplicação da grade em coordenadas de saída sem deformá-la posteriormente. Comparar com convencional em movimento. Pixels quadrados: retirar do menu final, preservar internamente para testes e migrar preferência de modo seguro. Manter Original como padrão e preferir somente um widescreen após avaliação. Revisão incremental compartilhada com feature/ui-next e feature/backend-foundation, preservando testes de cada frente. Nenhuma integração à main. Refinamento visual ainda não implementado nesta revisão documental.

## V2.4c — adaptativo equilibrado e menu experimental simplificado

Curva anterior reprovada visualmente. Nova mistura de 65% uniforme e 35% adaptativa cúbica, com menor diferença de escala entre centro e bordas. Testes de monotonicidade, simetria e limites locais para NES e GB. Pixels quadrados removidos do seletor público; preferência antiga 1 migra para Original (2 legado também). Modo interno preservado para testes. Menu agora Original, Adaptativo e Convencional, últimos dois em comparação temporária. A grade Slang ainda é deformada pela malha; não declarar sua uniformidade corrigida. Próxima etapa deve avaliar composição em coordenadas finais, sem sacrificar resolução ou áudio. Revisão incremental: nenhuma dependência, alocação, acesso externo ou alteração de áudio; testes de migração e geometria atualizados. CI e validação visual pendentes; main intacta.

## V2.4d — catálogo enxuto e suspensão do adaptativo

CI 46283299077 aprovado, mas usuária confirmou que a distorção do adaptativo equilibrado continua perceptível. Decisão: ocultar o adaptativo sem apagar implementação nem testes internos; preferência persistida 3 migra para Original. Menu público: Original do console (padrão) e Widescreen (convencional, valor 4 preservado). Pixels quadrados continuam internos. Uniformidade da grade adaptativa fica suspensa junto com o modo; eventual retomada depende de decisão explícita da usuária. Prosseguir para V2.5 Brickboy DMG e paletas, inicialmente revisar licença, dependências, parâmetros temporais e custo do pipeline; manter Pixel Transparency bloqueado até autorização. Revisão incremental: mudança restrita a menu/configuração, teste de migração atualizado, sem alterações de áudio, shader, ROM ou dependências. CI desta alteração pendente; main intacta; distribuição pública continua condicionada à investigação Defender anterior.

## V2.5a — Brickboy DMG experimental

Integração do upstream Apache-2.0 kathoc/brickboy-dmg-shader fixado em befc4d78c3d236ad029222504a79cd1bdb5e1ab3; CI copia somente assets e documentos, sem executar scripts upstream, preserva licença e autoria. Três presets derivados com paletas aprovadas, ghost moderado e grain desligado. Seis passagens, incluindo feedback float: não reutilizar frames estáticos nesses modos. Menu mantém seleção de shader e precedência de amostragem Slang. Teste de inicialização dos três presets adicionado. Ainda não há avaliação de fidelidade, desempenho, compatibilidade de feedback ou comportamento em widescreen; CI pendente. Sem alteração de áudio ou main. Assets upstream obtidos no CI por commit fixado; compilação local requer a mesma preparação. Pixel Transparency continua bloqueado. Revisão incremental: limites e fallback existentes, nenhuma DLL nova, assets sem download em runtime. Defender anterior permanece pendente.

## V2.5a — correção de empacotamento

CI 46290640659: Linux ASan/UBSan, testes unitários Windows e compilação aprovados; empacotamento falhou com `git: command not found` (127), antes de executar testes GPU. Adicionado pacote git ao ambiente MSYS2 Windows, normalizado caminho temporário via cygpath e verificado hash do asset grain. Teste GPU mantém verificação de falha e acrescenta leitura de pixel; ainda não comprova fidelidade ou ausência de fallback silencioso. Sem mudança no executável de produção, dependências de runtime ou áudio. CI pendente; main intacta.

## V2.5a — regressão dos testes do menu

CI 46291330213: empacotamento corrigido; quatro renderizadores passaram, presets Brickboy carregaram/executaram quatro quadros por teste, cores e fidelidade ainda não validadas. Testes dos cores NES/GB/GBC e caminho com acentos passaram. Falha final em test_menu: duas expectativas antigas do ciclo de três shaders, agora seis. Atualizado teste para percorrer todos os modos, validar gravação individual, reabrir com DMG Verde e manter restauração de padrões. Sem alterações no código de produção nem remoção de testes. CI novo pendente. Primeiro quadro Brickboy no Mesa llvmpipe levou cerca de 1,1 s; não representa desempenho sustentado nem GPU física. Main intacta; revisão e validação em hardware pendentes.

## Decisão de arquitetura — editor de efeitos (29/11/2026)

Validação manual V2.5a: 26/27 aprovados, nenhum reprovado, persistência da paleta ainda não validada manualmente. Usuária deseja controle de intensidade do ghosting. Log enviado: primeiro quadro 800x720 16,53 ms; médias de 600 amostras 519x467 3,35 ms e 445x400 2,94/2,44/2,40 ms; modo exato não identificado pelo log. Não extrapolar para tela cheia ou Switch. Sem nova detecção Defender no teste, parecer anterior ainda pendente.

Decisão explícita: manter paletas DMG associadas à família LCD/Brickboy, não oferecer paleta global independente. Editor contextual: seletor/dropdown de família (Nenhum, LCD, CRT e futuras famílias); carrossel horizontal de variantes quando necessário (LCD: DMG Original, Verde clássico, Pocket); parâmetros específicos da família, com navegação por teclado/controle e persistência validada. Combos guardam efeito, variante e parâmetros, mais frame/overlay quando disponíveis. Evitar combinações incompatíveis e excesso de opções. Roadmap aprovado: V2.5b parâmetros configuráveis e persistentes; V2.6 CRT; V2.7 frames/overlays; V2.8 combos; V2.9 interface completa do editor. V2.5b deve validar limites, defaults e migração, preservar IDs existentes, avaliar API de parâmetros em runtime e adicionar identificação de preset ao diagnóstico. Não confundir protótipo interativo com implementação real. Adaptativo suspenso; Pixel Transparency bloqueado por licença. Revisão incremental obrigatória. Esta alteração é documental, sem mudanças funcionais ou main.

## Conceito visual e proposta de antecipação do editor

Documento dedicado: [CONCEITO_EDITOR_VISUAL.md](CONCEITO_EDITOR_VISUAL.md). Usuária aprovou dropdown de família e carrossel contextual, curvatura CRT e uso exclusivamente estético das referências sem licença, inclusive Pixel Transparency. Proposta: antecipar editor mínimo junto ao refinamento DMG (V2.5c), antes do CRT e LCD GBC; ordem funcional ainda sujeita à confirmação. Nenhuma alteração funcional nesta revisão.

## V2.5b — parâmetros DMG configuráveis e persistentes

Ordem aprovada pela usuária: antecipar editor DMG antes de CRT/GBC. CI anterior 46312504177 aprovado. Implementados ajustes inteiros 0–100 por variante DMG (ghost, grade, sombra), defaults 20/62/34 iguais aos parâmetros existentes, persistência por chaves fixas em fofita_menu.cfg e migração por defaults em arquivos antigos. Aplicação em runtime por libra_gl_filter_chain_set_param, somente ao iniciar ou mudar valores; API opcional para não impedir presets antigos, fallback SDL em erro DMG. Log identifica preset e ajustes. Testes de limites, isolamento, persistência e alteração em runtime adicionados. Nenhuma interface nova ainda; V2.5c introduzirá dropdown/carrossel e edição. Revisão: nomes de parâmetros internos fixos, sem novos caminhos externos, nenhuma alocação adicional relevante, áudio intacto, sem novas DLLs. CI e teste físico pendentes; intensidade percebida não equivale necessariamente a porcentagem física. Defender anterior pendente; main intacta.

## V2.5b — suspensão e retorno à base validada

CI 46314309450 aprovado, porém usuária relatou nova detecção Defender Behavior:Win32/DefenseEvasion.A!ml (2147738096) em 29/11/2026; três registros de remediação bem-sucedida, sem ameaça ativa ou execução indicada pelo Defender, mas usuária relata ter aberto o executável antes do alerta. Não concluir falso positivo ou ausência de execução a partir disso. Por decisão da usuária, restaurar árvore funcional de 0e2f0ae (V2.5a validada), preservando histórico e documentação. Não usar exclusões, desativar proteção, modificar código para evitar detecção ou distribuir amostra bloqueada. Preservar artefato original e hashes; análise oficial anterior pendente. Próxima etapa: revisão de código e reconstrução incremental da funcionalidade por motivos de engenharia, com testes de persistência e API separados; não tomar ausência de alerta como prova de segurança. Se recorrência, interromper e realizar auditoria aprofundada; distribuição pública permanece bloqueada até esclarecimento. Nenhuma alteração em main.

## V2.5b.1 — reconstrução: persistência isolada

CI da base restaurada 46323862643 aprovado. Implementação limitada a configuração e testes: ajustes 0–100 por variante DMG, defaults 20/62/34, chaves fixas, rejeição de overflow e sufixos inválidos, validação antes de gravar, reset e preservação ao salvar outras preferências. Testes unitários de limites, migração e round-trip; teste de menu de preservação e reset. Revisão incremental: nenhuma alteração em shader_manager, slang_backend, GL, áudio, dependências ou workflow; sem acesso novo à rede. A rotina existente de gravação do arquivo de menu ainda não é atômica e mantém tratamento de erros limitado; não declarar isso corrigido. Ajustes ainda não afetam renderização nem possuem interface. CI pendente. Não usar ausência de detecção como prova de segurança; amostra anteriormente bloqueada não deve ser restaurada ou executada. Parecer Defender pendente e distribuição pública bloqueada. Main intacta.

## Cores e materiais dos cartuchos

CI da base 46324753394 (8e112f0) aprovado. Pedido da usuária: camadas, paleta, materiais, brilho em wallpaper escuro e cores próprias por roda RGB. Camadas GBC, de trás para a frente: assets/gbc/body/cartridge_back.png (recebe a cor), cartridge_chipset.png e cartridge_base.png (imagens enviadas pela usuária; as duas primeiras apenas redimensionadas para o canvas 730x835, a placa com o furo alinhado ao ponto do molde). Verso e placa são opcionais por console e só aparecem em materiais transparentes; NES e GB não têm essas camadas. "Original" (padrão) continua desenhando o molde sem alteração; a etiqueta nunca é tingida. Materiais: plástico, translúcido, glitter, metálico (sem a mancha escura central das fotos) e brilho no escuro (acende com luminância central do fundo < 85, apaga > 105). Tons aproximados a partir de fotos; Orange provisório. Tela em Customização > Cores dos cartuchos, escolha por console e até 12 cores do usuário em fofita_cores.cfg (ignorado pelo Git).

Revisão incremental: sem alteração em shader_manager, slang_backend, GL, áudio, núcleos, dependências ou workflow; sem rede ou novas permissões. Arquivo novo é lido com larguras limitadas e validação de id e material; entradas inválidas são ignoradas; sem arquivo, tudo fica "Original". Camada ausente ou de tamanho diferente é ignorada; falha ao criar a textura volta ao molde original. A gravação de fofita_cores.cfg não é atômica (erro de gravação é informado na tela de cores). Texturas são compostas na CPU somente quando a cor muda (cerca de 0,1 s no pior caso medido em ambiente Linux); durante o arraste, a prévia é recomposta no máximo a cada 90 ms. Fofita_menu.cfg e preferências DMG não mudam de formato.

Testes: tests/test_cores.c (paleta, persistência, entradas inválidas, camadas, dourado, brilho, HSV) em run_unit.sh; no Linux local, com ASan/UBSan, test_unit e test_cores sem falhas, test_cores também com detecção de vazamentos. Percurso das telas por teclado e mouse simulados com renderer sem janela, em wallpaper claro e escuro (harness local, não versionado). Não testado: Windows físico, mouse e controle reais, wallpaper GIF (usa o primeiro quadro) e desempenho em máquina fraca. CI pendente. Passar no CI ou não haver alerta não prova segurança; parecer Defender pendente e distribuição pública bloqueada. Main intacta.

## Cores por cartucho e ajustes da janela

CI anterior 46328666547 (639760f) aprovado. Ajustes pedidos pela usuária, que substituem a seleção por console descrita acima: a cor agora é por jogo (hash FNV-1a do caminho da ROM, como em fofita_cards.cfg; renomear ou mover a ROM perde a escolha). Customização > Cor do cartucho abre para o jogo em foco, com a capa na prévia; setas ou -/= trocam de cartucho no carrossel. Linhas antigas "console=" de fofita_cores.cfg são ignoradas, sem migração, e somem na próxima gravação. Botão Usar removido (clique ou Enter aplica). Editar e Apagar aparecem e funcionam somente em cores do usuário; cores prontas são protegidas. A janela usa a mesma função de estilo das demais janelas, que segue o estilo da barra lateral. Editor escolhido por seletor: roda com barra de brilho (Enter permite mover o ponto com setas/controle) ou barras de matiz, saturação, brilho e RGB; padrão roda, preferência gravada.

Como vizinhos podem ter cores diferentes, o carrossel mantém até 8 conjuntos de texturas por console e cor (substitui o menos usado); uma combinação fora do cache é composta na CPU e pode causar pequena pausa. Limite de 4096 jogos com cor.

Revisão incremental: sem alteração em shader_manager, slang_backend, GL, áudio, núcleos, dependências ou workflow; sem rede ou novas permissões. Memória das escolhas cresce sob demanda e é liberada ao recarregar. Testes: test_cores atualizado (isolamento entre jogos, persistência, editor, limite, entradas inválidas, proteção das cores prontas); no Linux local com ASan/UBSan sem falhas, test_cores também com detecção de vazamentos. Percurso local com teclado e cliques simulados nos três estilos sem falhas (harness não versionado, renderer sem janela). Não testado: Windows físico, mouse e controle reais, desempenho ao rolar uma biblioteca com muitas cores em máquina fraca. CI pendente. Passar no CI não prova segurança; parecer Defender pendente e distribuição pública bloqueada. Main intacta.

### Botões do estilo colorful e centralização de textos (30/11/2026)

- Estilo colorful: botões da janela "Cor do cartucho" preenchidos em rosa (C84682) com texto branco; setas dos seletores em selos rosa; o foco é um contorno por fora do botão. Claro e escuro não mudaram de cor.
- Causa do texto descentrado: no atlas Lato os glifos começam cerca de 3 px à direita e as maiúsculas têm o meio em y=18 da célula; o código centrava pela altura nominal. Corrigido em `ui_texto_y_no_meio` e `ui_texto_desenhar_centro`, usado nos botões, seletores, linhas das janelas e avisos. A correção horizontal vale para todo texto centralizado.
- Revisão: somente desenho; sem mudança de persistência, padrões, arquivos ou permissões.
- Limitações: conferido por capturas no Linux (renderizador por software); Windows físico não testado. Relógio e ícone de bateria não foram ajustados. Ausência de alerta não prova segurança; distribuição pública segue bloqueada.

## V2.5b.2 — integração dos parâmetros DMG

Base atual 2648b9f, CI 46417263749 aprovado; preservadas alterações posteriores da interface. Usuária aprovou manualmente V2.5b.1. Integração usa API oficial set/get da librashader já fixada, valida três parâmetros internos e confirma leitura de volta na cadeia; aplica apenas quando necessário, no contexto GL correto, com fallback existente em erro. Menu sincroniza preferências ao carregar/restaurar. Log identifica modo/preset e valores. Teste GPU altera parâmetros em runtime e verifica rejeição de valor inválido. Sem alterações de áudio, permissões, dependências ou workflow. Revisão incremental de limites, lifetime e erros; CI novo pendente, efeito visual e custo real não medidos. Gravação não atômica permanece. Nenhuma mudança destinada a interferir na detecção do Defender; investigação anterior e bloqueio de distribuição pública permanecem. Interface visual dos controles fica para V2.5c. Main intacta.

## Frente transversal — auditoria de licenças e titularidade (30/11/2026)

Ver [AUDITORIA_LICENCAS.md](AUDITORIA_LICENCAS.md). Preferência inicial: código e assets próprios gratuitos, modificáveis e redistribuíveis para fins não comerciais; Ko-fi voluntário sem paywall. Licença definitiva pendente; incompatibilidade relevante deve ser apresentada à titular para eventual reconsideração do uso comercial. Revisar cores, bibliotecas, assets, contribuições, artefatos CI e pacote final em paralelo ao motor visual; resolução obrigatória antes de distribuição pública. Nenhuma alteração funcional.

## V2.5c.1 — editor funcional inicial

CI V2.5b.2 46431368117 e base documental 46443068781 aprovados. Editor acessível na linha de shader das configurações de vídeo, com dropdown de famílias Nenhum/LCD/Diagnóstico, carrossel textual DMG e amostra das quatro cores, ajustes de ghosting/grade/sombras em passos de 5 pontos, restaurar variante, aplicar/cancelar. Rascunho local sem modificar motor ou arquivo até aplicar. Mantidos IDs e diagnósticos. Mouse usa regiões esquerda/direita; teclado usa setas e Enter/Esc, controle depende do mapeamento existente. Revisão incremental: índices limitados, nenhuma alocação nova ou dependência, sem alterações no motor GL ou áudio. Teste menu cobre cancelar/aplicar, isolamento e reabrir. Ainda não é prévia real nem layout final; teste físico e CI pendentes. Persistência existente não atômica. CRT/GBC serão adicionados aos poucos por referências independentes, sem copiar material não autorizado. Investigação Defender e auditoria licenças pendentes, main intacta.

## V2.5c.2 — navegação e configurações simplificadas

Base 3348ee8, CI 46455781069 aprovado; usuária validou ajustes DMG e relatou navegação confusa. Editor agora tem layout próprio com dropdown sobreposto (Esc cancela escolha), setas explícitas, sliders clicáveis, foco sem salto circular, ações separadas e amostra de paleta. Diagnóstico oculto da seleção normal (código preservado). Menu vídeo: proporção, editor, restaurar e voltar; escala automática e Sharp Bilinear sem shader, modos internos preservados, configs antigas normalizadas ao carregar. Termos conhecidos mantidos. Testes de menu atualizados; revisão de índices, limites, ausência de alocações e dependências novas; persistência existente não atômica permanece. Sem prévia real ainda: próxima etapa é cena animada procedimental com shader real e isolamento de histórico. CI e testes físicos pendentes; slider por clique, sem arraste nesta versão. Segurança Defender e auditoria de licenças pendentes; main intacta.

## V2.5c.2a — acabamento visual do editor

Base 376c662, CI 46475134491 aprovado. Feedback manual: barra fina e rodapé ultrapassando painel. Aumentada altura da variante e paleta até 24 px lógicos, extremos arredondados, título da variante separado, setas centralizadas, coluna de porcentagens com folga, área de rodapé reservada e texto ajustado/centralizado pela métrica do atlas. Hit-test dos sliders inclui extremos 0/100 e limita coordenada. Navegação, presets, persistência e motor preservados. Teste de menu passa pelas três variantes; CI novo e inspeção visual Light/Dark/Colorful e tamanhos físicos pendentes. Sem prévia animada ainda. Revisão incremental: geometria compartilhada, índices limitados, nenhum novo recurso externo ou permissão; main intacta. Auditorias pendentes.

## Auditoria de segurança — 30/11/2026
Terceiro alerta Defender: suspender avanço funcional, preservar snapshot 95c39a5 e artefato original. Revisão estática inicial e pendências em docs/AUDITORIA_SEGURANCA.md. Sem correções funcionais nesta etapa; sem conclusão sobre malware/falso positivo.

### Auditoria: etapa 2
Procedência investigada via logs da build 46480656303; primeira correção parcial SEG-03 no workflow (actions fixadas, recompilação de DLLs, inventário pré-Mesa, bloqueio de core de teste no pacote). Revisão e CI pendentes; sem mudanças funcionais no app. Ver docs/AUDITORIA_SEGURANCA.md. Rotina preventiva ampliada.

### Auditoria: etapa 3
Endurecimento do loader libretro (SEG-01), testes negativos e documentação; CI pendente. Fonte do FCEUmm ainda não confirmada, sem substituição.

### Auditoria: etapa 4
CI SEG-01 aprovado; implementar SEG-04/05 com teto de ROM e validação de API/estado, testes negativos; CI novo pendente. Ver auditoria.

### Auditoria: etapa 5
CI etapa 4 aprovado. FCEUmm oficial fixado e compilado no workflow, pacote deixa de copiar cores legados; fonte e licença incluídas. CI pendente. Revisão SEG-08/06/07 ainda pendente.

### Auditoria: etapa 6
CI FCEUmm aprovado. SEG-08 loader Windows restrito, teste negativo e documentação; CI pendente. SEG-06/07 seguem abertos.

### Auditoria: etapa 7
SEG-07 escrita temporária exclusiva e substituição de preferências, teste de falha e sucesso; CI pendente.

### Auditoria: etapa 8
SEG-06 limites iniciais para imagens estáticas; limites pré-decode de dimensões e GIF animado ainda pendentes. CI e testes negativos dedicados pendentes.

### Auditoria: etapa 9
Inventário CycloneDX inicial de binários e origem MSYS2, com bloqueio de binário sem origem; CI pendente. Revisão CVE ainda pendente.

### Auditoria: estabilização 9a
Três falhas de CI Windows com mesma causa: colisão de identificadores após inclusão de windows.h. Renomear símbolos locais, preservar testes e aguardar validação do CI. Etapa 6 aprovada.

### Auditoria: etapa 10a
CI estabilização aprovado; pré-validação de PNG/JPEG/GIF e testes negativos, CI pendente. Consulta CVE ainda aberta.

### Auditoria: etapa 10b
CI imagens aprovado. Verificação de consistência do SBOM e triagem OSV automatizada, relatório no pacote; validação formal de schema e cobertura completa ainda pendentes.

### Auditoria: etapa 11
Reduzir codecs SDL2_image para PNG/JPEG/GIF, fonte fixada, SBOM/OSV ajustados, bloqueio de codecs não requeridos. CI pendente. Triagem libjxl ainda não determina aplicabilidade upstream.

### Auditoria: etapa 11a
Princípios obrigatórios de segurança registrados; correção de escape do workflow e inventário PE estático automatizado. CI pendente, comparação efetiva ainda não realizada.

### Auditoria: etapa 12
CI 11a aprovado, redução 31→11 componentes; PE 10 binários, ASLR/NX/alta entropia presentes. Triagem Cargo.lock e mapeamentos OSV adicionais implementados; CI pendente. Schema formal e auditoria independente ainda pendentes.

### Auditoria: etapa 13
CI Rust aprovado; 12 alertas em lockfile, coletar evidência de compilação efetiva. Inventário de legado registrado sem apagar evidências. CI pendente.

### Auditoria: etapa 15
CI 13 aprovado; usuária confirmou testes manuais sem regressões e sem novo alerta Defender. Triagem RustSec: 3 avisos de manutenção e 1 vulnerabilidade (crossbeam-epoch). Atualização precisa para 0.9.20 no lockfile do build, preservar diff e lockfile efetivo. CI pendente. Não equivale a parecer antimalware.

### Auditoria: etapa 16
Limpeza dos arquivos legados do checkout e atualização das instruções de build; histórico preservado. CI pendente.

### Auditoria: etapa 17
Validação formal CycloneDX 1.6 via schemas oficiais fixados em 8a27bfd1be5be0dcb2c208a34d2f4fa0b6d75bd7 (tag 1.6.1), JSON Schema Draft7, referências locais; CI pendente. Não equivale a cobertura completa.

### Auditoria: etapa 18
Consolidação operacional em docs/ENCERRAMENTO_AUDITORIA.md. Crossbeam aprovado; faltam CI de limpeza/schema e confirmação de regressão. Retomar V2.5c após critérios de encerramento, com revisão incremental permanente; distribuição pública ainda bloqueada.

### Auditoria: etapa 20
CI final 46683801106 aprovado, schema validado; limpeza e correção Rust aprovadas. Encerramento técnico registrado. Próxima implementação V2.5c: prévia animada original com shader real e janela de edição. Teste manual final pendente. Front e back têm auditorias independentes; integração futura do front somente após conclusão da janela e auditorias, em branch separada. Main intacta.

### V2.5c — primeira microcena interativa
Cena original procedural 160x144, movimento A/D e pulo W, água animada, preview em coluna lateral quando há largura suficiente. Quatro níveis de cinza antes de shader DMG real; parâmetros temporários restaurados após cada quadro. Pet PNG local opcional até 32x32, fallback original; não distribuir Sierraassets nem Minifantasy, licença restringe extração/redistribuição. Cenário temporário e composição sujeitos a refinamento. CI e testes manuais pendentes; medir custo do readback, verificar cancelamento e layout compacto (sem preview nesta primeira versão). Não altera outras branches.

### V2.5c.1 — layout e controles
CI 46717917208 aprovado. Preservar exatamente as três paletas DMG. Layout inspirado no mockup: seletor superior direito, moldura da prévia, aplicar/cancelar no rodapé amplo; modo compacto anterior mantido. Entrada compartilhada com input_joypad: setas/D-pad e X/botão A, apenas com foco na prévia (clique/Tab, Esc retorna). Sprout Lands Basic Pack de Cup Nooble selecionado como conteúdo temporário não comercial, crédito e termos obrigatórios; não incluir pack integral. Cena ainda procedural nesta etapa; seleção e importação de sprites pendentes. CI e testes manuais pendentes, em especial foco, dimensões e desempenho. Sem novas dependências.

### V2.5c.2 — microcena Sprout Lands
CI layout 46757987364 aprovado. Composição temporária 160x144 com atlas exclusivo 160x208 de personagem e galinha (Sprout Lands Basic Pack, Cup Nooble). Água animada, direção/idle/caminhada/pulo com controles compartilhados. PNG com dimensões exatas, fallback procedural, liberação ao fechar. Termos e crédito em ui/preview/LICENSE.txt. Paletas preservadas. CI e inspeção visual pendentes. Sem nova dependência. Não distribuir comercialmente; substituir conteúdo temporário antes de mudança de licença.

### V2.5c.3 — prévia coerente e ampliada
Cena recomposta como fazenda de 320x288 (lago, pomar, campo, galinheiro, cercas) a partir dos mesmos recortes de ui/preview/scene.png; nenhum asset novo, licença e crédito inalterados. Tabelas geradas por tools/gerar_previa_mundo.py (previa_mundo.h). Câmera 160x144 segue o jogador; movimento nas quatro direções (setas/D-pad), pulo com X/botão A, colisão com lago, árvores, rochas, arbustos e cercas, ordenação por profundidade, sombras e três galinhas com trajeto automático. O ghosting agora é visível ao andar com a câmera. Saída em escala inteira (160x144 × k) com área da prévia ajustada ao múltiplo, sem pixels irregulares; coluna de controles reduzida para ampliar a prévia. Removido o texto "Previa ao vivo". Fallback procedural preservado (pet local opcional).
Não validado: compilação e execução (ambiente de edição sem SDL2), CI, aparência no jogo e desempenho com escala 3x. Verificado apenas por simulação da tabela de colisão (ponto inicial livre, quatro regiões alcançáveis). Pendências: janelas pequenas sem prévia, medição de desempenho, sprite de costas inexistente (andar para cima usa o último lado).

### V2.6c.1 — GBC primeiro e DMG Verde clássico
Prévia pausada por decisão da usuária. DMG Verde anterior renomeado Verde suave sem alterar valores/ID; novo Verde clássico saturado (ID 6), Pocket e Original intactos. LCD GBC (ID 7) selecionável no editor, valores fixos, sem ghosting; matriz RGB integrada por cobertura, fundo reflexivo e correção de cores em shader próprio de uma passada. Testar diretamente em jogo. CI e inspeção visual pendentes; não alegar fidelidade calibrada.

### V2.6c.2 — refinamento inicial GBC
Paletas DMG mantidas byte a byte conforme decisão da usuária. GBC: contraste mais limpo, cores preservadas, reflexividade moderada, máscara RGB fina com atenuação em escala baixa, sem ghosting. Corrigido teste de IDs persistidos. CI anterior falhou no gate histórico e na sonda Linux; gate preservado, validação pendente. Prévia em pausa.

### Recuperação de regressão — 03/12/2026
Pausa da evolução da prévia não implica desativação. Restauradas geometria lateral e navegação Tab do baseline 54e0cf7, preservando a fazenda de 530aeb3 e todos os recursos associados; GBC aplicado à prévia sem quantização DMG. Nenhuma mudança nas paletas ou shader GBC. CI e regressão manual pendentes; demais frentes intactas.

### Correcoes dos cartuchos apos teste — 18/12/2026
- **Placa no fundo:** gerada por tools/preparar_camadas_cartucho.py com ancora de base (contatos junto a abertura) em vez de centralizada. SNES medido na referencia "ref snes.png" (escala 1,015, contatos a ~14 px da borda); NES com o encaixe do print aprovado (verso de volta a silhueta da base); GBA com o recorte sob o pino do verso; N64 a 78% da placa original para caber na carcaca; NDS a 160% (sem referencia: ajuste de uma constante no script). GB e GBC mantidos como a usuaria enviou.
- **So frente (Atari 2600, Game Gear, Mega Drive/Genesis):** a grade de cores nao mostra translucido, glitter nem brilho no escuro (prontas e criadas pelo usuario); o editor mantem o carrossel sem essas opcoes e o texto "(so solidos)" saiu. A cor continua guardada, so fica oculta.
- **Etiquetas:** capas passam a ser lidas de labels/<id> em todos os consoles (a antiga assets/<id> segue como alternativa). SNES: a etiqueta e so a area de cima (438x196, cantos de baixo 15 px); antes cobria tambem o rebaixo do encaixe.
- **DS:** 70% do encaixe no carrossel, na grade e na previa da janela de cores (campo escala_cartucho_pct).
- **Editor de cor:** a cor nova parte da cor aplicada ao cartucho ou, no Original, da mediana de cor do corpo do molde (nao mais um azul fixo). Pink agora #DC85B6.
- **Previa da janela de cores:** volta a respeitar a proporcao do molde (perdida no 4e62ed5).

### Correcoes apos novo teste — 19/12/2026

- **Editor de cor:** a primeira celula (Original) mostra a cor real do molde do console em vez do texto "PNG"; uma cor nova parte dessa mesma cor.
- **Favoritos:** botao Voltar retirado da grade; a saida e por Esc/Backspace/Tab ou pelo coracao da barra lateral. O coracao do titulo e o do menu rapido agora sao um desenho preenchido e suave.
- **Menu rapido:** gamepad rosa no preset Colorful; no preset Light o icone do item selecionado usa a cor do painel para contrastar com o circulo claro.
- **SNES:** a etiqueta cobre a placa de cima ate o rebaixo (132,8,438,258), reduzindo as faixas laterais preenchidas quando a arte e mais quadrada que a area.
- **Icones de favoritos (19/12/2026):** menu rapido usa coracao com + (adicionar) ou − (remover); o titulo dos jogos favoritados usa o coracao de contorno na tinta e sombra do texto do titulo.
- **Carrossel de consoles (19/12/2026):** 14 artes novas em ui/consoles; icones opacos; sem contador e sem setas; faixa de 5 consoles centrada, como no menu default.
- **Pacotes de icones de consoles (25/12/2026):** `linhas-colorful`, `linhas-light` e `linhas-dark` em ui/consoles/styles, com os 14 consoles; escolha em Customizacao > Consoles.

- **Pilula e L1/R1 no carrossel de consoles (25/12/2026):** pilula padrao atras do cabecalho (opcao "Fundo do carrossel" em Customizacao > Carrossel de consoles), teclas L1/R1 nas pontas, selecao em capsula, sem contador em "Atualizar pacotes". Nao validado no aplicativo.
