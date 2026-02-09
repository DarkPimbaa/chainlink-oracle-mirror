# Sistema de Predicao de Movimento - ChainlinkMirror

  

> Documento tecnico para desenvolvedores

  

## TL;DR

  

Queremos sair de uma posicao na Polymarket **antes** do preco do Chainlink atualizar.

Para isso, precisamos responder: **"Se o nosso Mirror moveu $X, em quanto tempo o Chainlink Poly vai mover ~$X?"**

  

---

  

## 1. Onde Estamos

  

### 1.1 ChainlinkMirror - Status Atual

  

O sistema de agregacao de precos esta funcional e replicando o Chainlink com alta precisao.

  

| Metrica | Valor Anterior | Valor Atual |

|---------|----------------|-------------|

| Similaridade media | 99.88% | **99.99%** |

| Similaridade maxima | 99.91% | **99.9987%** |

| Lead time medio | 92ms | **81ms** |

| Fontes de dados | 5 exchanges | **8 fontes** |

  

### 1.2 Mudancas Implementadas

  

```

src/

├── exchanges/

│ ├── coingecko.py # NOVO - Data aggregator (mesmo que Chainlink usa)

│ ├── cryptocompare.py # NOVO - Data aggregator (mesmo que Chainlink usa)

│ ├── bitstamp.py # NOVO - Exchange USD

│ └── ...

├── aggregator/

│ └── median.py # MODIFICADO - Mediana simples + spread USDT corrigido

└── main.py # MODIFICADO - Integracao novas fontes

```

  

**Principais correcoes:**

1. **Algoritmo**: Mediana ponderada → Mediana simples (como Chainlink OCR)

2. **Spread USDT/USD**: 0.01% → 0.1% (valor realista de mercado)

3. **Fontes**: Adicionados data aggregators que o Chainlink usa (CoinGecko, CryptoCompare)

4. **Precisao**: Arredondamento para 8 decimais (como Chainlink)

  

### 1.3 O Problema Atual

  

**Similaridade estatica nao e suficiente.**

  

Saber que temos 99.99% de similaridade e util, mas nao responde:

- Se nosso preco subiu $100, o Chainlink vai subir $100 tambem?

- Quanto tempo demora para o Chainlink refletir esse movimento?

- Qual a probabilidade de esse movimento acontecer?

  

---

  

## 2. Nosso Objetivo

  

### 2.1 Cenario de Uso Real

  

```

1. Voce compra shares UP a $0.90

2. BTC cai $500 (detectado pelo Mirror em 81ms)

3. Chainlink ainda nao atualizou (demora ~100-1000ms)

4. Voce tem uma JANELA para vender antes do preco cair

  

Pergunta: Qual a probabilidade do share cair para $0.75?

Em quanto tempo isso vai acontecer?

Devo sair agora ou esperar?

```

  

### 2.2 O Que Precisamos Descobrir

  

| Pergunta | Resposta Necessaria |

|----------|---------------------|

| Mirror subiu $X | Chainlink vai subir ~$X? (probabilidade) |

| Quanto tempo? | Delay medio entre Mirror e Chainlink |

| Delta BTC → Share | Se BTC caiu X%, share cai quanto? |

| Confianca | R² do modelo de correlacao |

  

---

  

## 3. Sistema de Analise

  

### 3.1 Arquitetura

  

```

┌─────────────────────────────────────────────────────────────────┐

│ FASE 1: COLETA DE DADOS │

│ (delta_calculator/collector.py) │

├─────────────────────────────────────────────────────────────────┤

│ │

│ ┌──────────────┐ ┌──────────────┐ ┌──────────────┐ │

│ │ Exchanges │ │ Polymarket │ │ Chainlink │ │

│ │ WebSocket │ │ Shares WS │ │ via Poly │ │

│ └──────┬───────┘ └──────┬───────┘ └──────┬───────┘ │

│ │ │ │ │

│ ▼ ▼ ▼ │

│ ┌──────────────────────────────────────────────────────┐ │

│ │ SNAPSHOT │ │

│ │ - timestamp_ms │ │

│ │ - btc_open (abertura do candle 15m do Mirror) │ │

│ │ - btc_current (preco atual do Mirror) │ │

│ │ - btc_delta_pct (variacao % desde abertura) │ │

│ │ - up_ask, up_bid (preco shares UP) │ │

│ │ - down_ask, down_bid (preco shares DOWN) │ │

│ │ - minutes_remaining (14, 13, 12... 0) │ │

│ └──────────────────────────────────────────────────────┘ │

│ │ │

│ ▼ │

│ ┌──────────────┐ │

│ │ SQLite DB │ │

│ │ delta_data.db│ │

│ └──────────────┘ │

│ │

└─────────────────────────────────────────────────────────────────┘

│

▼

┌─────────────────────────────────────────────────────────────────┐

│ FASE 2: ANALISE │

│ (delta_calculator/analyzer.py) │

├─────────────────────────────────────────────────────────────────┤

│ │

│ Para cada minuto restante (14 → 0): │ ATENÇÃO!: share muda muitas vezes por segundo, pegar o preço do share uma vez por minuto é irreal, e não vai trazer resultados satisfatórios.

│ │

│ X = btc_delta_pct (variacao % do BTC) │

│ y = up_ask (preco do share UP) │

│ │

│ LinearRegression.fit(X, y) │

│ │

│ Resultado: │

│ - coef: sensibilidade (quanto share muda por % de BTC) │

│ - R²: qualidade do ajuste (0-1) │

│ - delta_btc_req: variacao BTC para share cair $0.15 │

│ │

└─────────────────────────────────────────────────────────────────┘

│

▼

┌─────────────────────────────────────────────────────────────────┐

│ FASE 3: PREDICAO (TODO) │

│ (a ser implementado) │

├─────────────────────────────────────────────────────────────────┤

│ │

│ ENTRADA: │

│ - btc_delta do Mirror (ex: -0.5%) │

│ - minutos restantes (ex: 8 min) │

│ - posicao atual (ex: shares UP a $0.90) │

│ │

│ SAIDA: │

│ - preco_share_previsto: $0.78 │

│ - probabilidade_stop: 95% │

│ - acao_recomendada: "VENDER AGORA" │

│ │

└─────────────────────────────────────────────────────────────────┘

```

  

### 3.2 Fluxo de Dados do Collector

  

```python

# Sincroniza com candles de 15 minutos

market_ts = (timestamp // 900) * 900 # Arredonda para 15min

  

# Loop de coleta (a cada 100ms por 15 minutos)

while time.time() < market_ts + 900:

snapshot = Snapshot(

btc_open=preco_abertura,

btc_current=preco_atual_mirror,

btc_delta_pct=(preco_atual - preco_abertura) / preco_abertura,

up_ask=preco_share_up,

minutes_remaining=(fim - agora) / 60

)

db.save(snapshot)

sleep(0.1)

```

  

**Frequencia de amostragem:** 10 snapshots/segundo = ~9000 pontos por candle de 15min

  

---

  

## 4. O Que Falta Implementar

  

### 4.1 Monitor de Correlacao Temporal

  

Precisamos de um novo script que responda:

  

```

Mirror subiu $100 no instante T

Chainlink subiu $X no instante T+delay

  

Medir:

- delay medio (ms)

- correlacao de magnitude (Mirror $100 → Chainlink $?)

- taxa de "follow" (% das vezes que Chainlink segue o Mirror)

```

  

**Arquivo sugerido:** `src/analysis/temporal_correlation.py`

  

```python

@dataclass

class MovementCorrelation:

mirror_delta: float # Variacao do Mirror em USD

chainlink_delta: float # Variacao do Chainlink em USD

delay_ms: int # Tempo ate Chainlink refletir

magnitude_ratio: float # chainlink_delta / mirror_delta

followed: bool # Chainlink seguiu a direcao?

  

class TemporalAnalyzer:

def __init__(self):

self.movements: List[MovementCorrelation] = []

  

def record_movement(self, mirror_price, chainlink_price, timestamp):

# Detectar movimento significativo no Mirror (ex: > $50)

# Aguardar Chainlink atualizar

# Registrar correlacao

pass

  

def get_statistics(self):

# Delay medio, taxa de follow, ratio medio

pass

```

  

### 4.2 Predicao de Stop

  

```python

def should_exit_position(

btc_delta_pct: float,

minutes_remaining: int,

current_share_price: float,

stop_level: float = 0.75

) -> dict:

"""

Decide se deve sair da posicao baseado nos dados historicos.

  

Retorna:

{

"predicted_share_price": 0.78,

"probability_hit_stop": 0.95,

"recommendation": "EXIT",

"confidence": 0.87 # R² do modelo

}

"""

# Carregar coeficientes do modelo para este minuto

model = load_model(minutes_remaining)

  

# Prever preco do share

predicted_price = model.predict(btc_delta_pct)

  

# Calcular probabilidade de atingir stop

# (baseado em distribuicao historica dos erros)

prob_stop = calculate_probability(predicted_price, stop_level)

  

return {

"predicted_share_price": predicted_price,

"probability_hit_stop": prob_stop,

"recommendation": "EXIT" if prob_stop > 0.8 else "HOLD",

"confidence": model.r2

}

```

  

### 4.3 Validacao do Lead Time

  

```python

class LeadTimeValidator:

"""

Valida se o lead time do Mirror e consistente.

  

Pergunta: Quando o Mirror detecta movimento,

quanto tempo ate Chainlink refletir?

"""

  

def measure_lead_time(self, mirror_movements, chainlink_updates):

"""

Para cada movimento do Mirror > threshold:

1. Registrar timestamp e magnitude

2. Aguardar Chainlink atualizar

3. Medir delay e magnitude final

"""

pass

  

def get_lead_time_distribution(self):

"""

Retorna:

- Percentil 50 (mediano): 81ms

- Percentil 90: 150ms

- Percentil 99: 500ms

"""

pass

```

  

---

  

## 5. Como Rodar a Coleta

  

### 5.1 Iniciar Collector

  

```bash

# Ativar venv

source venv/bin/activate

  

# Rodar por algumas horas para coletar dados

python -m src.delta_calculator.main

  

# Logs vao para delta_collector.log

# Dados vao para delta_data.db

```

  

### 5.2 Analisar Dados

  

```bash

# Apos coletar dados suficientes (recomendado: 4+ horas)

python -m src.delta_calculator.analyzer

```

  

**Output esperado:**

  

```

ANALISE DE DINAMICA DE MERCADO

================================

Total de pontos: x

Mercados analisados: 12

  

Minuto 14 (n=9000)

R²: 0.8734 (Qualidade ajuste)

Sensibilidade: 2.3456 share price / 100% btc

Delta BTC para -15c share: -6.39%

  

Minuto 8 (n=9000)

R²: 0.9123

Sensibilidade: 3.1234

Delta BTC para -15c share: -4.80%

  

Minuto 2 (n=9000)

R²: 0.9567

Sensibilidade: 4.5678

Delta BTC para -15c share: -3.28%

```

  

**Interpretacao:**

- Quanto mais proximo do fim (minuto 0), maior a sensibilidade

- R² alto = modelo confiavel

- Delta BTC menor no fim = pequenas mudancas causam grande impacto

  

---

  

## 6. Estrutura de Arquivos

  

```

chainlinkMirror/

├── src/

│ ├── main.py # ChainlinkMirror principal

│ ├── exchanges/ # Clientes de exchanges

│ │ ├── binance.py

│ │ ├── coinbase.py

│ │ ├── kraken.py

│ │ ├── okx.py

│ │ ├── bybit.py

│ │ ├── bitstamp.py # NOVO

│ │ ├── coingecko.py # NOVO

│ │ └── cryptocompare.py # NOVO

│ ├── aggregator/

│ │ └── median.py # Agregacao com mediana simples

│ ├── analysis/

│ │ ├── comparator.py # Compara Mirror vs Chainlink

│ │ └── temporal_correlation.py # TODO: Correlacao temporal

│ ├── delta_calculator/

│ │ ├── collector.py # Coleta snapshots

│ │ ├── analyzer.py # Analise de correlacao

│ │ ├── database.py # SQLite wrapper

│ │ └── main.py # CLI do delta calculator

│ └── polymarket/

│ └── client.py # Cliente WebSocket Polymarket

├── docs/

│ ├── analise_hft_strategy.md # Documento original

│ └── sistema_predicao_movimento.md # ESTE DOCUMENTO

├── delta_data.db # Banco SQLite com snapshots

└── delta_collector.log # Logs do collector

```

  

---

  

## 7. Proximos Passos

  

### 7.1 Imediato (Prioridade Alta)

  

1. **Rodar collector por 4-8 horas**

- Coletar dados de multiplos candles

- Diferentes condicoes de mercado (alta volatilidade, baixa volatilidade)

  

2. **Implementar temporal_correlation.py**

- Medir delay real entre Mirror e Chainlink

- Validar se 81ms e consistente

  

### 7.2 Curto Prazo

  

3. **Implementar predicao de stop**

- Usar coeficientes do analyzer

- Calcular probabilidade de atingir stop

  

4. **Backtesting**

- Simular estrategia com dados historicos

- Medir taxa de acerto

  

### 7.3 Medio Prazo

  

5. **Integracao com bot de trading**

- API Polymarket para ordens

- Execucao automatica quando probabilidade > threshold

  

---

  

## 8. Metricas de Sucesso

  

| Metrica | Target | Atual |

|---------|--------|-------|

| Similaridade Mirror/Chainlink | >99.9% | 99.99% |

| Lead time | <100ms | 81ms |

| R² do modelo de correlacao | >0.85 | A medir |

| Taxa de predicao correta | >90% | A medir |

| Reducao de perda (stop loss) | >50% | A medir |

  

---

  

## 9. FAQ Tecnico

  

### Por que mediana simples e nao ponderada?

  

O Chainlink usa mediana simples em todos os niveis do OCR (Off-Chain Reporting).

Cada node tem peso igual no consenso final.

  

### Por que CoinGecko e CryptoCompare?

  

Esses sao os mesmos data aggregators que os node operators do Chainlink usam.

Eles ja fazem volume-weighting internamente, entao basta pegar a mediana.

  

### Por que o spread USDT/USD de 0.1%?

  

USDT tipicamente negocia entre $0.9987-$0.9996.

O spread de 0.01% anterior era muito pequeno e causava vies sistematico.

  

### Quanto tempo de coleta e necessario?

  

Minimo: 4 horas (16 candles de 15min)

Recomendado: 24 horas (96 candles)

Ideal: 1 semana (diferentes condicoes de mercado)

  

---

  

## 10. Contato e Contribuicoes

  

Este e um projeto em desenvolvimento ativo.

Principais areas que precisam de contribuicao:

  

- [ ] Implementar `temporal_correlation.py`

- [ ] Melhorar modelo de predicao (talvez XGBoost ao inves de LinearRegression)

- [ ] Adicionar mais data sources

- [ ] Implementar backtesting framework

- [ ] Integracao com API de trading Polymarket