export const pointSource = `fn point(x: f64, y: f64, amplitude: f64) -> Point {
    let u = x * x - y * y;
    let v = 2 * x * y;
    return {
        x: (580 * x + amplitude * (u * u - v * v)) as i32,
        y: (580 * y - amplitude * 2 * u * v) as i32,
    };
}`;

export function orbitProgram(point = pointSource) {
  return `// One radius is 1000 units.
struct Point { x: i32, y: i32 }

struct Orbit {
    points: Vector<Point>,
    period_ms: i32,
    trails: i32,
}

// Add a smaller circle that turns four times in the other direction.
${point}

fn orbit(strength: i32) -> Orbit {
    let amplitude = (strength as f64) * 4;
    var points: Vector<Point> = [];
    var x = 1.0;
    var y = 0.0;
    // Rotate by two degrees per sample.
    let c = 0.9993908270190958;
    let s = 0.034899496702501;
    for _ in 0..180 {
        points.push(point(x, y, amplitude));
        let next = c * x - s * y;
        y = s * x + c * y;
        x = next;
    }
    return { points: &&points, period_ms: 9000, trails: 3 };
}

test "zero strength draws a circle" {
    let path = orbit(0);
    check(path.points[0].x == 580);
    check(path.points[0].y == 0);
}
`;
}

export const orbitSource = orbitProgram();

export const orbitExample = {
  id: 'orbit',
  entry: 'src/main.cv',
  previewEntry: 'src/orbit.cv',
  title: { en: 'Animate an orbit', zh: '绘制动态轨迹' },
  description: {
    en: 'Edit point in orbit.cv to change the curve. Set period_ms to 5000 for a five-second lap.',
    zh: '修改 orbit.cv 中的 point 函数可以改变曲线。把 period_ms 改为 5000，光点每五秒转一圈。',
  },
  defaultView: 'preview',
  source: `import .orbit using orbit;

let path = orbit(60);
println("Samples:", path.points.length());
`,
  files: { 'src/orbit.cv': orbitSource },
  selectedFile: 'src/orbit.cv',
} as const;
