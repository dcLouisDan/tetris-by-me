const canvas = document.getElementById("tetris");
const ctx = canvas.getContext("2d");

const COLS = 10;
const ROWS = 20;
const BLOCK_SIZE = 30;

const CANVAS_WIDTH = COLS * BLOCK_SIZE;
const CANVAS_HEIGHT = ROWS * BLOCK_SIZE;

const gridArrayEmpty = Array.from({ length: ROWS }, () => Array(COLS).fill(0));
const gridArrayState = Array.from({ length: ROWS }, () => Array(COLS).fill(0));
const gridArrayCurrent = Array.from({ length: ROWS }, () =>
  Array(COLS).fill(0)
);
const colors = [
  "#00000000", // Empty
  "#ff0000ff",
  "#00ff00ff",
  "#0000ffff",
  "#ffff00ff",
  "#ff00ffff",
  "#00ffffff",
  "#ffffffff",
];

const shapes = [
  {
    geometry: [
      [1, 0, 0, 0],
      [1, 0, 0, 0],
      [1, 0, 0, 0],
      [1, 0, 0, 0],
    ],
    color: colors[1],
    size: 4,
  },
  {
    geometry: [
      [1, 1],
      [1, 1],
    ],
    color: colors[2],
    size: 2,
  },
  {
    geometry: [
      [1, 0, 0],
      [1, 1, 0],
      [1, 0, 0],
    ],
    color: colors[3],
    size: 3,
  },
];

// rotation states: 0 = 0, 1=90, 2=180, 3=270
const cursor = { x: 0, y: 0, rotation: 3 };
let shapeIndex = 2;
let currentShape = shapes[shapeIndex];

function init_canvas() {
  canvas.width = CANVAS_WIDTH;
  canvas.height = CANVAS_HEIGHT;

  ctx.fillStyle = "#494949ff";
  ctx.fillRect(0, 0, canvas.width, canvas.height);
}

function init_controls() {
  document.addEventListener("keydown", (event) => {
    switch (event.key) {
      case "z":
        cursor.rotation = (cursor.rotation + 1) % 4;
        break;
      case "x":
        shapeIndex = (shapeIndex + 1) % shapes.length;
        currentShape = shapes[shapeIndex];
        break;
      case "ArrowUp":
        if (cursor.y - 1 >= 0) cursor.y -= 1;
        break;
      case "ArrowDown":
        if (cursor.y + 1 < ROWS) cursor.y += 1;
        break;
      case "ArrowLeft":
        if (cursor.x - 1 >= 0) cursor.x -= 1;
        break;
      case "ArrowRight":
        if (cursor.x + 1 < COLS) cursor.x += 1;
        break;
    }
  });
}

function draw_block(x, y, color) {
  ctx.fillStyle = color;
  ctx.fillRect(x * BLOCK_SIZE, y * BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE);
  ctx.strokeStyle = "#000000ff";
  ctx.strokeRect(x * BLOCK_SIZE, y * BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE);
}

function draw_shape(x, y, shape) {
  switch (cursor.rotation) {
    case 0:
      for (let r = 0; r < shape.size; r++) {
        for (let c = 0; c < shape.geometry[r].length; c++) {
          if (shape.geometry[r][c] !== 0) {
            draw_block(x + c, y + r, shape.color);
          }
        }
      }
      break;
    case 1:
      for (let r = 0; r < shape.size; r++) {
        for (let c = 0; c < shape.geometry[r].length; c++) {
          if (shape.geometry[r][c] !== 0) {
            draw_block(x + shape.size - 1 - r, y + c, shape.color);
          }
        }
      }
      break;
    case 2:
      for (let r = 0; r < shape.size; r++) {
        for (let c = 0; c < shape.geometry[r].length; c++) {
          if (shape.geometry[r][c] !== 0) {
            draw_block(
              x + shape.size - 1 - c,
              y + shape.size - 1 - r,
              shape.color
            );
          }
        }
      }
      break;
    case 3:
      for (let r = 0; r < shape.size; r++) {
        for (let c = 0; c < shape.geometry[r].length; c++) {
          if (shape.geometry[r][c] !== 0) {
            draw_block(x + r, y + shape.size - 1 - c, shape.color);
          }
        }
      }
  }
}

function draw_grid() {
  ctx.strokeStyle = "#515151ff";
  for (let r = 0; r <= ROWS; r++) {
    ctx.beginPath();
    ctx.moveTo(0, r * BLOCK_SIZE);
    ctx.lineTo(CANVAS_WIDTH, r * BLOCK_SIZE);
    ctx.stroke();
  }

  for (let c = 0; c <= COLS; c++) {
    ctx.beginPath();
    ctx.moveTo(c * BLOCK_SIZE, 0);
    ctx.lineTo(c * BLOCK_SIZE, CANVAS_HEIGHT);
    ctx.stroke();
  }
}

function clear_grid() {
  ctx.fillStyle = "#494949ff";
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  draw_grid();
}

function game_loop() {
  clear_grid();
  draw_shape(cursor.x, cursor.y, currentShape);
  requestAnimationFrame(game_loop);
}

init_canvas();
init_controls();
game_loop();
