// Everything here follows the scroll position, both ways. Without it the page is complete and still.
(() => {
  const root = document.documentElement, calm = matchMedia('(prefers-reduced-motion: reduce)');
  const $ = (s, e = document) => [...e.querySelectorAll(s)], clamp = v => Math.min(1, Math.max(0, v));
  const clock = $('.clock')[0], time = $('b', clock)[0], round = $('.round', clock)[0], reel = $('.reel')[0], track = $('.track')[0];
  const parts = $('[data-round]'), drawn = $('[data-p]'), hero = $('.hero')[0], bar = $('.top')[0];
  let queued = false;

  function measure() {
    root.classList.toggle('live', !calm.matches);
    reel.style.setProperty('--run', Math.max(0, track.scrollWidth - innerWidth) + 'px');
    draw();
  }
  function draw() {
    queued = false;
    const h = innerHeight, y = scrollY, end = root.scrollHeight - h, done = end > 0 ? clamp(y / end) : 0;
    const left = Math.round(300 * (1 - done));
    time.textContent = Math.floor(left / 60) + ':' + String(left % 60).padStart(2, '0');
    clock.style.setProperty('--left', 1 - done);
    clock.classList.toggle('end', left === 0);
    let now = parts[0];
    for (const p of parts) if (p.getBoundingClientRect().top < h * .55) now = p;
    round.textContent = now.dataset.round;
    bar.classList.toggle('over', y < h * .8);
    if (calm.matches) return;
    hero.style.setProperty('--p', clamp(y / h));
    const r = reel.getBoundingClientRect();
    reel.style.setProperty('--p', clamp(-r.top / (r.height - h)));
    for (const e of drawn) { // 0 when it comes in from below, 1 at the part of the screen its data-p says
      const b = e.getBoundingClientRect();
      if (b.top < h * 1.2 && b.bottom > -h * .2) e.style.setProperty('--p', clamp((h - b.top) / (h * +e.dataset.p)));
    }
  }
  const ask = () => { if (!queued) { queued = true; requestAnimationFrame(draw); } };
  addEventListener('scroll', ask, { passive: true });
  addEventListener('resize', measure);
  addEventListener('load', measure);
  calm.addEventListener('change', () => location.reload());
  measure();

  // The arena answers the mouse a little: the back moves less than the front of the cage.
  if (matchMedia('(hover: hover) and (pointer: fine)').matches && !calm.matches)
    hero.addEventListener('pointermove', e => {
      const x = e.clientX / innerWidth - .5;
      $('.cage', hero)[0].style.transform = `translateX(${x * -14}px)`;
      $('.back', hero)[0].style.transform = `translateX(${x * 8}px)`;
    });

  // New Year: octagon fireworks, only while they are on the screen.
  const sky = $('.year canvas')[0], g = sky.getContext('2d'), pause = $('.pause')[0], colours = ['#e6ff1f', '#5fd4ff', '#ff4a8a', '#ffffff'];
  let sparks = [], seen = false, stopped = calm.matches, next = 0, last = 0, w = 0, h = 0;
  function size() {
    const d = Math.min(2, devicePixelRatio || 1);
    w = sky.clientWidth; h = sky.clientHeight; sky.width = w * d; sky.height = h * d; g.setTransform(d, 0, 0, d, 0, 0);
  }
  function burst(x, y, big) {
    const c = colours[Math.random() * colours.length | 0], n = 8, turn = Math.PI / 8;
    for (let side = 0; side < n; side++) for (let k = 0; k < 7; k++) { // points along the sides of an octagon
      const a = side * 2 * Math.PI / n + turn, b = a + 2 * Math.PI / n, t = k / 7;
      const vx = Math.cos(a) * (1 - t) + Math.cos(b) * t, vy = Math.sin(a) * (1 - t) + Math.sin(b) * t;
      sparks.push({ x, y, vx: vx * big, vy: vy * big, life: 1, c });
      if (k % 2) sparks.push({ x, y, vx: vx * big * .5, vy: vy * big * .5, life: .85, c: '#ffffff' });
    }
  }
  function frame(t) {
    if (!seen || stopped) return;
    const dt = Math.min(.04, (t - last) / 1000); last = t;
    if (t > next) { burst(w * (.12 + Math.random() * .76), h * (.1 + Math.random() * .3), Math.min(w, 900) * (.2 + Math.random() * .16)); next = t + 520 + Math.random() * 700; }
    paint(dt); requestAnimationFrame(frame);
  }
  function paint(dt) {
    g.clearRect(0, 0, w, h); g.lineCap = 'round'; g.lineWidth = 2.4;
    sparks = sparks.filter(s => (s.life -= dt * .62) > 0);
    for (const s of sparks) {
      const k = Math.exp(-1.9 * dt); s.vx *= k; s.vy = s.vy * k + 42 * dt; s.x += s.vx * dt; s.y += s.vy * dt;
      g.globalAlpha = Math.min(1, s.life * 1.5); g.strokeStyle = s.c; g.beginPath(); g.moveTo(s.x, s.y); g.lineTo(s.x - s.vx * .05, s.y - s.vy * .05); g.stroke();
    }
    g.globalAlpha = 1;
  }
  function still() { sparks = []; for (const [x, y, b] of [[.22, .24, .3], [.55, .16, .24], [.82, .28, .32]]) burst(w * x, h * y, Math.min(w, 900) * b); for (let i = 0; i < 16; i++) paint(.03); }
  const start = () => { last = performance.now(); requestAnimationFrame(frame); };
  size(); if (stopped) still();
  addEventListener('resize', () => { size(); if (stopped) still(); });
  new IntersectionObserver(([e]) => { const was = seen; seen = e.isIntersecting; if (seen && !was && !stopped) start(); }).observe(sky);
  const label = () => { pause.textContent = stopped ? pause.dataset.play : pause.dataset.pause; pause.setAttribute('aria-pressed', stopped); };
  pause.hidden = false; label();
  pause.addEventListener('click', () => { stopped = !stopped; label(); if (!stopped && seen) start(); });
})();
