# Desenvolvimento do Fofita — Backend + Visual Engine

Esta branch usa builds de fonte verificada. Não executar binários de commits antigos nem copiar DLLs legadas para o pacote.

## Obter uma build de desenvolvimento

1. Abra Actions > Build Fofita - Windows e selecione a branch integration/backend-visual-complete.
2. Confira o commit e todos os jobs da execução. Use somente artefatos de CI aprovado para testes autorizados.
3. Baixe Fofita-Windows, confira o SHA-256 do ZIP com os metadados do artefato, extraia em pasta separada e confira SHA256SUMS.txt (Git Bash: sha256sum -c SHA256SUMS.txt, na pasta Fofita).
4. Verifique com o antivírus ativo. Se houver alerta, não execute nem restaure da quarentena; registre o incidente.
5. Para testes autorizados, use suas ROMs legalmente obtidas nas subpastas dos 14 consoles. Apenas FCEUmm integra o pacote; instale os demais cores conforme cores/README.md. Gambatte é usado também nos testes CI.

## Reproduzir a compilação

A receita de referência é .github/workflows/build-windows.yml: MSYS2 MINGW64, GCC, SDL2-compat/SDL3, SDL2_image 2.8.12 compilado com PNG/JPEG/GIF, FCEUmm de commit fixado, librashader compilado em Windows MSVC via tools/compilar_librashader.sh. Replicar os comandos e versões da execução desejada; pacotes do MSYS2 e imagens dos runners ainda podem variar. Não é uma promessa de reprodução bit a bit. Não há script local único de empacotamento validado.

Em Linux/Codespaces, bash .devcontainer/check-linux.sh verifica módulos portáveis; bash tests/run_unit.sh executa testes unitários com as dependências SDL2/OpenGL instaladas. Não substituem o CI Windows.

## Segurança

Consultar docs/INTEGRACAO_BACKEND_VISUAL.md, docs/ROTINA_REVISAO.md, docs/AUDITORIA_SEGURANCA.md e docs/INVENTARIO_LEGADO.md. Não versionar ROMs ou binários compilados localmente. O pacote contém relatórios SHA256SUMS.txt, SBOM.cdx.json, PE-IMPORTS.json e relatórios de vulnerabilidades. CI aprovado não autoriza distribuição pública.
