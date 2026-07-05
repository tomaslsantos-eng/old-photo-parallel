# Old Photo Parallel — Processamento Paralelo de Imagens em C

Programa em C que aplica um efeito de fotografia antiga (contraste, suavização, textura envelhecida e sépia) a um conjunto de imagens, explorando **paralelismo com threads POSIX (pthreads)** para reduzir o tempo total de processamento.

Projeto desenvolvido no âmbito da Unidade Curricular de **Programação Concorrente**, no Instituto Superior Técnico (ano letivo 2024/2025), em grupo de dois alunos.

O projeto foi dividido em duas fases, que exploram duas estratégias diferentes de distribuição de trabalho entre threads. Ambas estão incluídas neste repositório.

## Estrutura do repositório

```
.
├── old-photo-parallel-A/     # Fase A: divisão estática de imagens por thread
├── old-photo-parallel-B/     # Fase B: distribuição dinâmica de imagens (fila de trabalho)
└── relatorio-desempenho/     # Relatório de avaliação de desempenho (speedups, testes em 2 computadores)
```

## Fase A — Distribuição estática

Cada thread recebe, à partida, um subconjunto fixo e disjunto de imagens (dividido o mais equilibradamente possível) e processa-as até ao fim, sem voltar a comunicar com as restantes threads.

```bash
cd old-photo-parallel-A
make
./old-photo-parallel-A <diretorio> <n_threads> <-name|-size>
```

**Exemplos:**
```bash
./old-photo-parallel-A ./dir-1 4 -size
./old-photo-parallel-A ./dir-2 8 -name
```

## Fase B — Distribuição dinâmica

Em vez de um lote fixo, as threads partilham uma fila de trabalho comum, protegida por um mutex: assim que uma thread termina uma imagem, vai buscar a próxima disponível. Isto equilibra melhor a carga quando as imagens têm tamanhos/tempos de processamento muito diferentes — uma thread com imagens mais leves acaba por processar mais imagens no total.

Inclui ainda uma funcionalidade de estatísticas em tempo real: premindo `S` + Enter durante a execução, é apresentado o número de imagens já processadas, as que faltam, e o tempo médio de processamento.

```bash
cd old-photo-parallel-B
make
./old-photo-parallel-B <diretorio> <n_threads> <-name|-size>
```

**Exemplos:**
```bash
./old-photo-parallel-B ./dir-1 4 -size
./old-photo-parallel-B ./dir-2 8 -name
```

## Dependências

Ambas as versões dependem da biblioteca **libGD** para leitura, manipulação e escrita de imagens JPEG/PNG.

```bash
# Ubuntu/Debian
sudo apt install libgd-dev

# Fedora/RedHat
sudo dnf install gd-devel

# macOS
brew install gd
```

## Comportamento comum às duas versões

- Processa todas as imagens `.jpeg` presentes na pasta indicada (outros formatos e ficheiros são ignorados).
- Antes de dividir o trabalho, ordena as imagens em memória por nome (`-name`) ou por tamanho crescente (`-size`).
- Aplica sequencialmente 4 transformações a cada imagem: `contraste → suavização → textura envelhecida → sépia`.
- Guarda os resultados numa subpasta criada automaticamente (`old_photo_PAR_A` ou `old_photo_PAR_B`, consoante a versão), com o mesmo nome do ficheiro original.
- **É seguro reexecutar o programa**: se o processamento for interrompido a meio, uma nova execução ignora as imagens já processadas (verificação feita com `access()`), continuando apenas as que faltam.
- Regista os tempos de execução (total, por thread, e da parte não paralelizada) num ficheiro `timing_<n_threads>-<name|size>.txt`, guardado na pasta de saída.

## Relatório de desempenho

A pasta `relatorio-desempenho/` contém o relatório entregue com a análise de speedups obtidos com diferentes números de threads (1, 2, 3, 4, 5, 8, 16 e 24), testados em dois computadores com características distintas, comparando as estratégias de distribuição estática (Fase A) e dinâmica (Fase B).

## Autor

Projeto desenvolvido para a disciplina de Programação Concorrente (IST) — trabalho de grupo, 2024/2025.
