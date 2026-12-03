# Auditoria de segurança — feature/ui-next

Início: 01/12/2026. Referência: correções e relatório da feature/visual-engine (snapshot 03b710108401f0d9356f08704e54a503bed158fe). Escopo independente; nenhuma integração funcional autorizada nesta etapa. A aprovação da Visual Engine não se transfere automaticamente.

| Controle | Estado inicial |
|---|---|
| Rotina incremental e princípios de segurança | Aplicados nesta etapa |
| Actions fixadas por SHA | Aplicadas nesta etapa; CI pendente |
| SHA-256 e procedência do pacote | Já existentes; revalidar |
| Inventário dos 67 legados, origens e imports PE | Pendente |
| SEG-01/08: loaders e dependências | Revisão de diferenças pendente |
| SEG-04/05: ROMs, ABI, ciclo de vida | Revisão pendente |
| SEG-06: decodificação e limites de imagens | Revisão pendente |
| SEG-07: persistência atômica | Revisão pendente; preservar recursos específicos |
| Codecs mínimos, cores de fonte fixada | Pendente; não remover arquivos antes de validar substituições |
| SBOM, schema, OSV, licenças e análise antimalware | Pendente |

Preservar interface, temas, navegação, recursos e configurações. Testar regressões visuais e formatos de imagem. Integrar com Visual Engine somente após auditoria das duas frentes e conclusão da janela de edição, em branch de integração separada, com testes cruzados.

Não publicar nem integrar à main enquanto pendências de segurança/licença forem relevantes. CI verde não é parecer antimalware. Nenhum binário legado removido nesta etapa. Correções posteriores em commits pequenos com evidências.

### Revisao incremental — 03/12/2026 — gate e testes de imagens frontend

**Escopo:** workflow Windows, scripts de verificacao da revisao e dos 18 assets canonicos, fixtures negativas e documentacao. `ui_menu.c`, `image_processor.c`, temas e outras funcionalidades nao foram alterados.

- **Rastreabilidade:** baseline `e96aabd`; toda mudanca posterior de C/H/shell/CI requer esta nova secao no mesmo commit. Checkout integral e Actions por SHA de 40 digitos para evitar tags mutaveis.
- **Integridade e regressao:** verificar antes de compilar assinatura PNG, IHDR, limites 8 MiB e 4096x4096 para 18 icones dos tres presets, rejeitar PNG falso, truncado, ausente e dimensoes excessivas; vetar iconografia legada. Proveniencia, pacotes e SHA256 permanecem no build; adicionar `REVIEW-STATUS.txt` explicitando distribuicao nao autorizada.
- **Limites:** cabecalho valido nao prova arquivo seguro; nao sao testados todos os outros decodificadores, GIF, arquivos de usuario, analise maliciosa, licencas, inventario DLL e builds Switch. Pendencias SEG-01/02/04/05/06/07/08 anteriores permanecem. O workflow nao substitui auditoria humana ou integracao controlada com Visual Engine/backend. CI ainda pendente nesta revisao.
