# Days 11-20

## Phase 3 Summary (20x20 Grid Taxi)
- Filtered NPC car colors in pickNpcColorIndex() to exclude BLACK, WHITE, RED, and YELLOW.
- Differentiated collision penalties in NonPrintableKeys() by taxi and entity type (obstacles: -4 / -2, NPC cars: -2 / -3, pedestrians: -5).
- Implemented handlePassengerAction() for pickup (Manhattan distance <= 1) and drop-off (+10 at the green destination), bound to Spacebar in PrintableKeys().
- Kept obstacle spawning customizable via obstacleCount and pickFreeRoadCell() while preserving road playability.
