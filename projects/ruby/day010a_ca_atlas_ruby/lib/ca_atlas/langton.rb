# frozen_string_literal: true

module CAAtlas
  # Generalized Langton's Ant for arbitrary L/R turn words of length k:
  # - Forward & exact inverse (reversible) simulation
  # - Automated periodic highway detector (period P, displacement (dx, dy), onset step)
  # - Symmetry & chaos classification
  # - Multi-ant optional simulation and tight bounding-box grid export
  module Langton
    # Directions: 0=N(0,-1), 1=E(+1,0), 2=S(0,+1), 3=W(-1,0)
    DX = [0, 1, 0, -1].freeze
    DY = [-1, 0, 1, 0].freeze

    BIAS = 1 << 23
    MASK24 = (1 << 24) - 1

    module_function

    def pack_xy(x, y)
      ((y + BIAS) << 24) | ((x + BIAS) & MASK24)
    end

    def unpack_x(key)
      (key & MASK24) - BIAS
    end

    def unpack_y(key)
      (key >> 24) - BIAS
    end

    # Generate all 254 L/R words of length 1..7 in deterministic length/lexicographic order.
    def all_words_upto(max_len = 7)
      words = []
      (1..max_len).each do |len|
        (0...(1 << len)).each do |mask|
          w = +''
          (len - 1).downto(0) { |b| w << (((mask >> b) & 1).zero? ? 'L' : 'R') }
          words << w
        end
      end
      words
    end

    def parse_turns(word)
      word.each_char.map { |ch| ch == 'R' ? 1 : -1 }
    end

    # Run a single generalized ant on a sparse Hash grid using lossless 24-bit biased coordinates.
    def simulate_ant(word, steps:, record_trace: true)
      turns = parse_turns(word)
      k = turns.length
      grid = Hash.new(0)
      x = 0
      y = 0
      dir = 0
      min_x = 0
      max_x = 0
      min_y = 0
      max_y = 0
      trace = record_trace ? Array.new(steps) : nil

      t = 0
      while t < steps
        key = pack_xy(x, y)
        c = grid[key]
        turn = turns[c]
        dir = (dir + turn) & 3
        nc = (c + 1) % k
        if nc.zero?
          grid.delete(key)
        else
          grid[key] = nc
        end
        trace[t] = (dir << 4) | c if record_trace
        x += DX[dir]
        y += DY[dir]
        min_x = x if x < min_x
        max_x = x if x > max_x
        min_y = y if y < min_y
        max_y = y if y > max_y
        t += 1
      end

      {
        word: word,
        k: k,
        steps: steps,
        grid: grid,
        x: x,
        y: y,
        dir: dir,
        bounds: [min_x, max_x, min_y, max_y],
        trace: trace,
        nonzero_cells: grid.length
      }
    end

    # Verify exact reversibility: forward T steps -> backward T steps -> exact empty grid & (0,0,0).
    def verify_reversible(word, steps: 500)
      turns = parse_turns(word)
      k = turns.length
      grid = Hash.new(0)
      x = 0
      y = 0
      dir = 0

      steps.times do
        key = pack_xy(x, y)
        c = grid[key]
        dir = (dir + turns[c]) & 3
        nc = (c + 1) % k
        nc.zero? ? grid.delete(key) : (grid[key] = nc)
        x += DX[dir]
        y += DY[dir]
      end

      mid_nonzero = grid.length
      steps.times do
        x -= DX[dir]
        y -= DY[dir]
        key = pack_xy(x, y)
        nc = grid[key]
        c_prev = (nc - 1) % k
        c_prev.zero? ? grid.delete(key) : (grid[key] = c_prev)
        dir = (dir - turns[c_prev]) & 3
      end

      {
        word: word,
        steps: steps,
        mid_nonzero: mid_nonzero,
        exact_reverted: (x.zero? && y.zero? && dir.zero? && grid.empty?)
      }
    end

    # Detect periodic highway or bounded cycle from trace array and trajectory positions.
    def analyze_ant(word, steps: 20_000)
      turns = parse_turns(word)
      k = turns.length
      grid = Hash.new(0)
      x = 0
      y = 0
      dir = 0
      min_x = 0
      max_x = 0
      min_y = 0
      max_y = 0
      trace = Array.new(steps)
      xs = Array.new(steps + 1, 0)
      ys = Array.new(steps + 1, 0)

      t = 0
      while t < steps
        key = pack_xy(x, y)
        c = grid[key]
        dir = (dir + turns[c]) & 3
        nc = (c + 1) % k
        nc.zero? ? grid.delete(key) : (grid[key] = nc)
        trace[t] = (dir << 4) | c
        x += DX[dir]
        y += DY[dir]
        xs[t + 1] = x
        ys[t + 1] = y
        min_x = x if x < min_x
        max_x = x if x > max_x
        min_y = y if y < min_y
        max_y = y if y > max_y
        t += 1
      end

      # Search smallest exact period P in [2..1500] repeating across tail window
      tail_check = 600
      period = nil
      disp_x = 0
      disp_y = 0
      onset = nil

      max_p = [1500, (steps - 200) / 3].min
      (2..max_p).each do |p|
        win = [3 * p, tail_check].max
        next if win + p > steps

        ok = true
        i = steps - win
        while i < steps
          if trace[i] != trace[i - p]
            ok = false
            break
          end
          i += 1
        end
        next unless ok

        dx = xs[steps] - xs[steps - p]
        dy = ys[steps] - ys[steps - p]
        period = p
        disp_x = dx
        disp_y = dy
        on = steps - win
        on -= 1 while on >= p && trace[on - 1] == trace[on - 1 - p]
        onset = on - p
        onset = 0 if onset.negative?
        break
      end

      sym_score = symmetry_score(grid, min_x, max_x, min_y, max_y)
      cls = if period && (disp_x != 0 || disp_y != 0)
              'highway'
            elsif period
              'bounded_cycle'
            elsif sym_score >= 0.85
              'symmetric_growth'
            else
              'chaotic'
            end

      {
        word: word,
        k: k,
        steps: steps,
        ant_class: cls,
        period: period || 0,
        disp_x: disp_x,
        disp_y: disp_y,
        onset: onset || -1,
        sym_score: sym_score,
        nonzero_cells: grid.length,
        bounds: [min_x, max_x, min_y, max_y],
        grid: grid
      }
    end

    # Maximum symmetry overlap among C2 rotation, X-mirror, and Y-mirror around bounding-box center.
    def symmetry_score(grid, min_x, max_x, min_y, max_y)
      return 1.0 if grid.empty?

      cx2 = min_x + max_x
      cy2 = min_y + max_y
      m_c2 = 0
      m_rx = 0
      m_ry = 0
      grid.each do |key, c|
        x = unpack_x(key)
        y = unpack_y(key)
        m_c2 += 1 if grid[pack_xy(cx2 - x, cy2 - y)] == c
        m_rx += 1 if grid[pack_xy(cx2 - x, y)] == c
        m_ry += 1 if grid[pack_xy(x, cy2 - y)] == c
      end
      [m_c2, m_rx, m_ry].max.to_f / grid.length
    end

    # Convert sparse Hash grid into dense cropped 2D matrix (capped at max_dim x max_dim via stride if huge).
    def grid_to_matrix(grid, bounds, max_dim: 96)
      min_x, max_x, min_y, max_y = bounds
      # Recompute tight bounds from non-zero cells when present
      unless grid.empty?
        xs = []
        ys = []
        grid.each_key do |k|
          xs << unpack_x(k)
          ys << unpack_y(k)
        end
        min_x, max_x = xs.minmax
        min_y, max_y = ys.minmax
      end
      raw_w = [max_x - min_x + 1, 1].max
      raw_h = [max_y - min_y + 1, 1].max
      stride = [1, ((raw_w - 1) / max_dim) + 1, ((raw_h - 1) / max_dim) + 1].max
      w = (raw_w + stride - 1) / stride
      h = (raw_h + stride - 1) / stride
      mat = Array.new(h) { Array.new(w, 0) }
      grid.each do |key, c|
        gx = (unpack_x(key) - min_x) / stride
        gy = (unpack_y(key) - min_y) / stride
        mat[gy][gx] = c if c > mat[gy][gx]
      end
      [mat, w, h, stride]
    end

    # Multi-ant optional simulation on bounded torus canvas W x H.
    def simulate_two_ants(word, width:, height:, steps:)
      turns = parse_turns(word)
      k = turns.length
      grid = Array.new(height) { Array.new(width, 0) }
      ants = [
        [width / 3, height / 2, 0],
        [(2 * width) / 3, height / 2, 2]
      ]
      steps.times do
        ants.each do |ant|
          x, y, dir = ant
          c = grid[y][x]
          dir = (dir + turns[c]) & 3
          grid[y][x] = (c + 1) % k
          ant[0] = (x + DX[dir]) % width
          ant[1] = (y + DY[dir]) % height
          ant[2] = dir
        end
      end
      grid
    end
  end
end
