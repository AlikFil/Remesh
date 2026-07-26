# Remesh Tool

Интерактивный инструмент ретопологии на C++17 + OpenGL.

## Возможности

- Загрузка OBJ мешей
- Рисование guide curves прямо на поверхности (SHIFT + ЛКМ)
- Показ singularities (valence 5 — красные, 6 — жёлтые, 3 — синие)
- Перемещение singularities по поверхности (режим Singularity + ЛКМ)
- Симметрия по X / Y / Z с настраиваемой плоскостью
- Remesh: subdivision + projection + relaxation + snap to guides
- Экспорт результата в OBJ

## Сборка (локально)

### Windows (Visual Studio 2022)
```bash
git clone <repo>
cd remesh-tool
cmake -B build -S . -A x64
cmake --build build --config Release
# EXE будет в build/Release/RemeshTool.exe
```

### Windows (MinGW)
```bash
cmake -B build -S . -G "MinGW Makefiles"
cmake --build build
```

### Linux
```bash
sudo apt install libgl1-mesa-dev libglu1-mesa-dev
cmake -B build -S .
cmake --build build
./build/RemeshTool
```

## Автосборка EXE через GitHub Actions

1. Создай репозиторий на GitHub.
2. Залей эти файлы (включая `.github/workflows/build.yml`).
3. Зайди в раздел **Actions** → **Build Windows EXE** → **Run workflow**.
4. Через ~5 минут в артефактах появится `RemeshTool.exe`.

## Управление

- **ЛКМ + движение** — вращение камеры
- **ПКМ + движение** — панорама
- **Колесо мыши** — зум
- **SHIFT + ЛКМ** (в режиме Guide) — рисовать линию на мешу
- **ЛКМ** (в режиме Singularity) — выбрать / двигать singularity

## Архитектура

- `mesh` — загрузка OBJ, нормали, валентность, GPU буферы
- `bvh` — AABB BVH для ray-triangle intersection (клики по мешу)
- `camera` — orbit camera
- `remesher` — subdivision triangles→quads, project to surface, Laplacian relax, snap to guides, symmetry
- `viewer` — OpenGL 2.1 рендер, ImGui панель, ввод
- `symmetry` — зеркалирование по плоскости

## Примечание

Это прототип / proof-of-concept. Алгоритм remesh — упрощённый (subdivision + relaxation).
Для production-качества как в Instant Meshes нужно добавить:
- N-RoSy orientation field с пользовательскими constraints
- Position field (PoSy) optimization
- Integer grid map extraction
- Глобальную симметрию полей

Но текущий код даёт рабочий пайплайн и визуальную основу для развития.
