# PROJETO: SHADOW SNIPER V2.0 (Polymarket HFT)

**Objetivo:** Operar mercados *BTC 15-min* explorando a latência de informação entre ChainlinkMirror (Fonte) e Polymarket/Chainlink (Destino) para eliminar slippage em caso de reversão.

## 1. Arquitetura de Dados (O "Chainlink Mirror")

O bot deve operar com dois fluxos de dados assíncronos e independentes:

* **Fluxo A (Gatilho Rápido - The Driver):**
* **Fonte:** ChainlinkMirror.
* **Função:** Calcular variação de preço.
* **Prioridade:** ALTA. Este fluxo dita as saídas de emergência.


* **Fluxo B (Execução - The Passenger):**
* **Fonte:** Polymarket/Clob API & WebSocket.
* **Função:** Monitorar Order Book, enviar ordens e verificar status da posição.
* **Prioridade:** MÉDIA.



---

## 2. Regras de Entrada (Entry Logic)

O bot só deve abrir posição se **TODAS** as condições abaixo forem verdadeiras:

1. **Janela de Tempo:** Faltando entre **6 minutos e 2 minutos** para o vencimento.
2. **Preço do Share (Poly):**
* Máximo: **$0.94** (Teto Rígido).
* Ideal: **$0.88 - $0.92**.
* *Nota:* Ignorar entradas acima de $0.95 (Risco/Retorno negativo).


3. **Buffer de Segurança (ChainlinkMirror):**
* Cálculo: `Distance = abs(ChainlinkMirror_Price - Strike_Price)`
* Regra: **Entrada proibida se Distance < $50.00**.
* *Motivo:* Evitar "Risco Gama Infinito" (Cara ou Coroa).



---

## 3. Estratégia de Saída (The "Shadow Stop")

**IMPORTANTE:** O Stop Loss **NÃO** deve olhar para o preço do share na Polymarket. Ele deve olhar exclusivamente para a variação do BTC na ChainlinkMirror.

### 3.1. Camada 1: Shadow Stop (Proteção de Volatilidade)

Se a variação do BTC na ChainlinkMirror (janela de tempo x) atingir o gatilho abaixo, **VENDA IMEDIATAMENTE**.

| Tempo Restante (Min) | Sensibilidade Estimada | Gatilho ChainlinkMirror (% Queda em Xms) | Ação |
| --- | --- | --- | --- |
| **6 min - 5 min** | Alta (~370) | **-0.035%** | `SELL_MARKET` |
| **4 min** | Muito Alta (~400) | **-0.030%** | `SELL_MARKET` |
| **3 min** | Crítica (~460) | **-0.025%** | `SELL_MARKET` |
| **< 2 min** | Exponencial | **-0.020%** | `SELL_MARKET` |

*Lógica:* Estamos vendendo a posição "às cegas" antes que o slippage destrua o preço do share na Polymarket.

### 3.2. Camada 2: Survival Trigger (Zona da Morte)

Monitoramento contínuo da distância para o Strike (`Distance To Strike`).

* **Condição:** Se `abs(ChainlinkMirror_Price - Strike_Price) < $40.00`.
* **Ação:** **FORCE EXIT (PANIC SELL).**
* **Motivo:** Se a gordura do BTC ficar menor que $40, qualquer candle de ruído pode causar reversão total (share ir a 0). Não pague para ver. Saia com o lucro ou prejuízo que tiver no momento.

### 3.3. Camada 3: Take Profit (Alvo)

* **Condição:** Bid na Polymarket >= **$0.99**.
* **Ação:** Vender Limit a $0.99 ou $1.00.

---

## 4. Regras de Execução (Engine)

1. **Tipo de Ordem de Stop:**
* **OBRIGATÓRIO:** Usar `FOK` (Fill or Kill), em caso de venda a 0.01c agredindo o book, a poly vai achar a melhor oferta automaticamente. Em caso de vender no bid >0.99 também usar FOK, só usar GTC se o mercado acabar com posição aberta para o dinheiro não ficar preso no "reedeem".


2. **Latência:**
* O loop de verificação da ChainlinkMirror deve rodar em thread separada para não ser bloqueado por requisições HTTP da Polymarket.



---

## 5. Parâmetros da Simulação (Dry-Run)

Para validar a solidez, a simulação deve registrar os seguintes dados para cada trade:

1. **Timestamp do Gatilho:** Momento exato (ms) que a ChainlinkMirror bateu o `-0.035%`.
2. **Snapshot da Poly (T=0):** Qual era o preço do Bid na Poly no momento exato do gatilho?
3. **Snapshot da Poly (T+100ms):** Qual era o preço do Bid na Poly 200ms depois (simulando tempo de rede)?
4. **Resultado Teórico:**
* `Entrada - Saída Simulada (T+100ms)`.


5. **Contagem de "Saves":** Quantas vezes o Shadow Stop disparou e o mercado realmente crashou (share foi < 30c)?
6. **Contagem de "Falsos Positivos":** Quantas vezes o Shadow Stop disparou, vendemos, mas o mercado recuperou e deu Win?

---

**Nota ao Desenvolvedor:**
O foco crítico desta estratégia é a **velocidade de reação ao chainlinkMirror**. Não tente "suavizar" os dados. Se o gatilho bater, dispare a venda. É melhor perder 10 centavos em um falso positivo do que perder 90 centavos esperando a confirmação da ChainlinkPoly.