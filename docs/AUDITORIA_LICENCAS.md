# Auditoria de licenças e titularidade — Fofita

## Política inicial — 30/11/2026
Código e assets próprios: acesso gratuito, estudo, modificações, forks e redistribuição para fins não comerciais; vedar exploração comercial e cobrança pelo acesso ou uso. Ko-fi oficial com doações voluntárias, sem condicionar acesso a pagamentos. PolyForm Noncommercial e CC BY-NC-SA são candidatas, não licenças adotadas. Se houver incompatibilidade relevante, apresentar alternativas à titular, que poderá reconsiderar a restrição comercial. Não alterar unilateralmente a licença nem relicenciar terceiros. A decisão definitiva depende da auditoria e, quando necessário, orientação jurídica.

## Inventário preliminar (88ad98f)
- FCEUmm: DLL versionada e incluída no ZIP; GPLv2 indicada; origem, versão e fonte correspondente pendentes.
- Gambatte: commit b14881d382d251c75dcf465ccc9e0f1e1bb39ca9; GPLv2 indicada; artefato CI de teste, fora do ZIP principal. Revisar obrigações do artefato e integração.
- SDL2, SDL2_image, SDL3/sdl2-compat: Zlib indicada; verificar versões e dependências transitivas.
- librashader 0.12.0: MPL-2.0 indicada; verificar licenças Rust, fonte correspondente e avisos já gerados.
- Brickboy DMG: befc4d78c3d236ad029222504a79cd1bdb5e1ab3, Apache-2.0; preservar créditos e avisos de alterações.
- zfast CRT: GPL-2.0-or-later; referência, não incorporar até decisão de compatibilidade. Pixel Transparency e Perfect CRT: inspiração estética apenas, autorização não confirmada.
- SameBoy e mGBA: candidatos, MIT e MPL-2.0 indicadas, confirmar versões e adequação.
- DLLs transitivas e antigas: inventário exato pendente.

## Etapas
1. Inventariar software, versões, hashes, origem, titulares, licenças SPDX, fonte correspondente; distinguir árvore Git, pacote, ferramentas e artefatos CI.
2. Cores: verificar origem do FCEUmm, fontes e obrigações GPL; analisar relação frontend/core, alternativas permissivas NES/GB/GBC e impactos. DLL separada ou download separado não resolve automaticamente copyleft.
3. Bibliotecas: conferir BUILD-PACKAGES, SHA256SUMS, BUILD-PROVENANCE, imports PE, runtimes, codecs e avisos.
4. Assets: inventariar autoria, origem, autorização e marcas de logo, ícones, fontes/atlas, wallpapers, sons, consoles, capas, templates e shaders. Não presumir titularidade.
5. Contribuições: verificar direitos dos colaboradores e estabelecer política de contribuição.
6. Após decisão: LICENSE, LICENSE-ASSETS, THIRD_PARTY_NOTICES, ASSET_CREDITS, textos de licenças, fontes e avisos exigidos; FUNDING.yml após receber endereço oficial Ko-fi.
7. Revisão pré-lançamento: resolver incompatibilidades e pendências de titularidade; verificar pacote final. Revisar prontamente obrigações relativas a artefatos/repositório já acessíveis. Não presumir isenção para CI.

## Status
Planejada, paralela ao motor visual, obrigatória antes da distribuição pública. Inventário preliminar não equivale a auditoria de binários ou parecer jurídico. Nenhuma licença nova, alteração de core, configuração Ko-fi ou autorização de distribuição concedida. Investigação Defender independente e pendente.

## Atualização de procedência FCEUmm
Fonte oficial fixada em fb919fb6fa881aaa6279b765d480220579e5c606; workflow inclui Copying, arquivo da fonte correspondente, comando de build e hashes. CI e revisão de obrigações completas pendentes. Não resolve compatibilidade da GPL com a licença não comercial pretendida para Fofita; distribuição pública permanece bloqueada. DLL antiga preservada para investigação, mas não copiada no novo pacote.
