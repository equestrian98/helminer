// Apply the saved palette before the stylesheet paints the first frame.
(() => {
  const key = 'helminer-theme';
  const options = ['system', 'dark', 'light'];
  const media = window.matchMedia('(prefers-color-scheme: dark)');
  let choice = 'system';
  try {
    const saved = localStorage.getItem(key);
    if (options.includes(saved)) choice = saved;
  } catch {}
  function apply() {
    const theme =
      choice === 'system' ? (media.matches ? 'dark' : 'light') : choice;
    document.documentElement.dataset.theme = theme;
    document.querySelector('meta[name="theme-color"]').content =
      theme === 'dark' ? '#0d1421' : '#f5f7fb';
    window.dispatchEvent(new Event('helminer-theme'));
  }
  apply();
  media.addEventListener('change', apply);
  document.addEventListener('DOMContentLoaded', () => {
    const control = document.getElementById('theme');
    control.value = choice;
    control.addEventListener('change', () => {
      choice = control.value;
      try {
        localStorage.setItem(key, choice);
      } catch {}
      apply();
    });
  });
})();
