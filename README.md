# Module Profession Orders (Work Orders)

Este módulo añade un sistema de **Pedidos de Profesión** rotativos al mundo de AzerothCore. Los jugadores pueden entregar materiales de recolección o artesanía a cambio de Oro y Experiencia.

## Características:
- **Rotación Diaria:** Los pedidos cambian automáticamente cada 24 horas (configurable).
- **Categorías:** Soporta pedidos de Recolección (Gathering) y Artesanía (Crafting).
- **Escalabilidad:** Los pedidos se filtran por el nivel del jugador.
- **Visuales:** Menú con iconos y efectos visuales al entregar.

## Instalación Manual

### 1. Base de Datos (SQL)
Ejecuta el archivo `sql/mod_profession_orders.sql` en tu base de datos `world`. Esto creará las tablas necesarias y el GameObject del tablero.

### 2. Configuración
Copia `conf/mod_profession_orders.conf.dist` a `conf/mod_profession_orders.conf` y ajusta los valores según tus necesidades:
- `RefreshInterval`: Horas entre rotaciones.
- `MaxGatheringOrders`: Cuántos pedidos de materiales mostrar.
- `MaxCraftingOrders`: Cuántos pedidos de ítems fabricados mostrar.

### 3. Compilación
1. Coloca la carpeta del módulo en `modules/`.
2. Regenera CMake.
3. Compila el core.

## Uso en el juego:
1. Crea el tablero en el mundo: `.gobject add 180000`.
2. Interactúa con él para ver los pedidos del día.
3. Si tienes los materiales, selecciona el pedido para entregarlo y recibir tu recompensa.

## Créditos:
Diseñado para incentivar el leveo y las profesiones en AzerothCore.
