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
