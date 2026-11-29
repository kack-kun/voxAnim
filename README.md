# VoxAnim

**VoxAnim** é um plugin para Unreal Engine 5 que importa, pré-visualiza, edita e reproduz sequências de animação baseadas em voxel art (arquivos `.vox` do MagicaVoxel), utilizando um **Voxel AnimGraph** próprio com máquina de estados, compilador e editor visual.

> *Import, preview, edit and play MagicaVoxel animation sequences.*

![play vox](Screenshots/1.png)
![play vox](Screenshots/2.png)

## Status

- **Versão:** 1.0.0
- **Engine alvo:** Unreal Engine 5.8 (Windows / Win64)
- **Categoria:** Animation
- **Estado do desenvolvimento:** ativo

## Funcionalidades

### Importação e assets de animação

- Importa arquivos `.vox` do MagicaVoxel como assets `UVoxelAnimSequence`.
- Cada sequência carrega os frames de pose, a paleta de cores (256 entradas RGBA) e a frame rate.
- Suporte a notifies de sequência (tempo, nome, som e efeito Niagara) e a sockets (transformações nomeadas com frame inicial one-based).

### Editor (`VoxelEditor`)

- Editor de sequência com preview 3D, scrapping por frame, sockets, notifies e propriedades.
- Asset actions e factory para `UVoxelAnimBlueprint`.
- Compilador Kismet customizado, registrado via `FKismetCompilerContext::RegisterCompilerForBP` com o `FVoxelAnimCompilerContext`.

### Runtime (`VoxelAnim`)

- `UVoxelAnimationInstance`: playback básico (play/stop/pause/resume, play rate, progresso, eventos de sequência e notifies).
- `UVoxelMeshComponent`: renderização de poses com instanced mesh por cor de paleta, material override, escala e centralização.

### Voxel AnimGraph

- `UVoxelAnimBlueprint` (UBlueprint) compila para `UVoxelAnimGeneratedClass` (UBlueprintGeneratedClass).
- Os nós são `USTRUCT` (`FVoxelAnimNode_Base` e derivados) armazenados no generated class, ligados por `LinkID`.
- Contrato de avaliação: `Initialize` → `Update` → `Evaluate`.
- A saída produz `FVoxelAnimPlaybackData` com entradas ponderadas; o `FVoxelAnimPlayer` seleciona a entrada principal (maior peso).

### State Machine

- Nó runtime `FVoxelAnimNode_StateMachine` com dados baked no generated class.
- Transições constantes e dinâmicas (via `UFunction` no instance).
- Conduits com prevenção de ciclo, jumps por nome, callbacks de entrada/saída, gráficos transitórios e prioridade de transições.

### Notifies

- Notifies de sequência (inclui wrap de loop e reprodução reversa).
- Notifies de duração (Begin / Tick / End).
- Notificações customizadas via `UFunction` mapeadas pelo compilador.
- Dispatch realizado após o render, garantindo que o notify veja pose/sockets atualizados.

## Requisitos

- Unreal Engine 5.8
- Windows (Win64)
- Plugin `Niagara` habilitado (definido no `VoxAnim.uplugin`)
- Projeto em C++

## Licença

Distribuído sob a licença **MIT**. Veja [LICENSE](LICENSE).

## Créditos e avisos

- Inspirado no [PaperZD](https://github.com/heavybullets/PaperZD), de heavybullets / Critical Failure Studio, distribuído sob a licença MIT.
- Este projeto é independente e **não é afiliado à Critical Failure Studio**.
- Avisos completos de terceiros em [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
