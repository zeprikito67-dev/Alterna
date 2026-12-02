# Alternative Spam Corrector (Geode, Geometry Dash 2.2091, Android ARM64)

Corretor de inputs para **alternative spam da Wave**, no estilo de um Input Buffer, pensado para
padrões rápidos/irregulares como o do Sakupen End. **Não automatiza nada**: só reordena ou
descarta inputs que o próprio jogador fez.

## ⚠️ Versão do Geode: use 6.x, não 5.x
- GD **2.2091** é suportado a partir do **Geode v6.0.0** (primeira release estável para 2.209x).
- Geode 5.x é para GD 2.2081 (a 5.11.2 só corrige crashes na 2.209 e diz ser "primariamente 2.2081").
- Por isso o `mod.json` pede `"geode": "6.0.0"` e `"gd": {"android": "2.2091"}`.
  Se sua instalação for GD 2.2081 + Geode 5.x, troque esses dois campos (o código usa as mesmas APIs).

## O que ele faz
Um hook em `GJBaseGameLayer::handleButton` vê cada press/release do botão de pulo **apenas da Wave**:

| Situação | Ação |
|---|---|
| Alternância normal (press, release, press…) | Passa direto, **zero atraso** |
| Press com o botão já apertado (2º dedo chegou antes do release do 1º) e o press anterior foi recente | Retém o press até o release chegar; entrega **release agora e press no passo seguinte** (ordem P,R,P,R preservada) |
| Press retido cujo release não veio dentro do buffer | Descartado (era toque extra: nenhum input extra é criado) |
| Release com botão já solto | Descartado |
| Hold longo (press anterior mais velho que a tolerância) | Não mexe em nada |

Invariantes: nunca cria press/release inexistente; nunca regulariza o ritmo (só atrasa um press
sobreposto por ~1 passo após o release real); fora da Wave, fora do `PlayLayer` ou com o mod
desligado, o comportamento é 100% vanilla. `Rhythm Adaptive Window` limita a espera a ~45% do período
médio dos seus cliques.

## Configurações (Geode → Mods → Alternative Spam Corrector → ⚙)
- **Enable Alternative Spam Correction**
- **Correction Strength** (0–100): escala o tempo máximo de retenção. 0 = sem correção.
- **Input Buffer (ms)**: espera máxima de um press sobreposto pelo release.
- **Input Timing Tolerance (ms)**: idade máxima do press anterior para contar como alternância.
- **Correction Mode** (customização): `Order and duplicates` / `Order only` / `Duplicates only`.
- **Rhythm Adaptive Window** e **Debug Log**.

Pontos de partida: strength 75, buffer 40, tolerância 120. Se sentir os cliques "atrasados", baixe
Strength/Buffer; se ainda perde cliques sobrepostos, suba um pouco.

## Estrutura
```
CMakeLists.txt  mod.json
src/Config.{hpp,cpp}             cache das settings
src/CorrectionEngine.{hpp,cpp}   lógica pura (testável fora do jogo)
src/hooks/GameLayerHook.cpp      GJBaseGameLayer::handleButton + processQueuedButtons
src/hooks/PlayLayerHook.cpp      reset em PlayLayer::resetLevel / onQuit
.github/workflows/build.yml      build Android64 no GitHub Actions
```

## Compilar

### Opção A (recomendada no celular): GitHub Actions
1. Crie um repositório no GitHub e envie **todos** estes arquivos (mantenha as pastas, inclusive `.github/workflows`).
2. Edite `mod.json`: troque `id` (`seunome.alternative-spam-corrector`) e `developer`.
3. Aba **Actions → Build Android64 → Run workflow**. Ao terminar, baixe o artefato
   `AlternativeSpamCorrector-Android64` e extraia o arquivo `.geode`.
4. Se a action não resolver (o projeto pode ter mudado de local), copie o workflow oficial do
   `geode-sdk/example-mod` / `geode-sdk/build-geode-mod` (pasta `examples`).

### Opção B: PC/Linux
```bash
# Geode CLI v4+ (necessário para Geode 6)
geode sdk install            # se ainda não tiver o SDK
cd $GEODE_SDK && git fetch --tags && git checkout v6.0.0 && cd -
geode sdk install-binaries
# Android exige o NDK instalado (variável ANDROID_NDK_ROOT)
geode build -p android64     # confira `geode build --help` se a flag diferir na sua versão
```
O `.geode` sai em `build/`. Exige **C++23** (já configurado no CMakeLists).

## Instalar no Android ARM64
1. Tenha o **Geode Launcher** com GD 2.2091 funcionando (Geode 6.x).
2. Copie o `.geode` para a pasta de mods do Geode, normalmente
   `Android/media/com.geode.launcher/game/geode/mods/` (confira no seu aparelho).
3. Reabra o jogo pelo Geode Launcher e ative o mod em Geode → Mods.

## Limitações (importante)
- **Não foi compilado nem testado no jogo.** Só a lógica de `CorrectionEngine` foi testada (6 cenários
  em C++ puro). Compile e, se aparecer erro, me envie o log.
- **Sem ID do dedo:** o jogo entrega apenas "press/release do botão", sem saber qual dedo. Por isso um
  *release órfão* (press retido e descartado por timeout, cujo dedo solta depois enquanto outro segue
  apertado) não é detectável. Solução futura: hook em `UILayer` (touch) para contar dedos; não incluída
  porque não verifiquei essas assinaturas.
- Em modo **Dual**, o mapeamento `isPlayer1`↔jogador segue o nome da doc; se invertido no seu caso,
  só afeta qual Wave é corrigida.
- Passos de física: assume `processQueuedButtons` chamado a cada passo. Se for por frame, o press
  retido chega até 1 frame depois (continua na ordem certa).
- Não corrige macros/replays de forma especial; desligue o mod ao usá-los.
- Outros mods que hookam `handleButton` (ex.: Click Between Frames) empilham normalmente no Geode,
  mas a ordem entre eles não foi testada.

## APIs usadas
Conferidas na documentação do Geode: `GJBaseGameLayer::handleButton(bool,int,bool)`,
`processQueuedButtons(float,bool)`, `PlayerObject::buttonDown(PlayerButton)`, `PlayerObject::m_isDart`,
`GJBaseGameLayer::m_player1/m_player2`.
**Não conferidas aqui** (uso comum do Geode, de memória): `PlayLayer::get()`, `PlayLayer::resetLevel()`,
`PlayLayer::onQuit()`, `PlayerButton::Jump`, `Mod::getSettingValue<T>`, `log::debug`, e as chaves
`control`/`one-of` do `mod.json`. Se o compilador reclamar de algum, é aí que olhar primeiro.
