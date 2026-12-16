async function fetchStatus() {
      try {
        const response = await fetch('/api/status');
        if (!response.ok) {
          throw new Error('Failed to fetch status: ' + response.status + ' ' + response.statusText);
        }
        const data = await response.json();
        document.getElementById('version').textContent = data.version || 'N/A';
        document.getElementById('serial').textContent = data.serial || 'N/A';
        document.getElementById('ip-address').textContent = data.ip || 'N/A';
        document.getElementById('free-heap').textContent = Number.isFinite(data.freeHeap)
          ? data.freeHeap.toLocaleString() + ' bytes'
          : 'N/A';
      } catch (error) {
        console.error('Error fetching status:', error);
      }
    }

    // Fetch status on page load
    fetchStatus();

(() => {
  const el = id => document.getElementById(id);
  let free;
  fetch('/api/status?capacity=1').then(r => r.json()).then(data => {
    if (Number.isFinite(data.sdFree)) {
      free = data.sdFree;
      el('capacity').textContent = (free / 1048576).toFixed(1) + ' MiB free on SD';
    }
  }).catch(() => {});
  function send(role, file) {
    return new Promise((resolve, reject) => {
      const req = new XMLHttpRequest();
      const tools = role === 'tools';
      req.open('POST', '/upload?path=' + (tools ? '/firmware' : '/') + '&stage=' + role);
      req.upload.onprogress = event => {
        if (event.lengthComputable) el('binProgress').value = 100 * event.loaded / event.total;
      };
      req.upload.onload = () => { el('binStatus').textContent = 'Checking ' + role + ' on device…'; };
      req.onload = () => req.status === 200 && req.responseText.startsWith('File uploaded successfully:')
        ? resolve() : reject(new Error(req.responseText || 'Upload failed'));
      req.onerror = req.onabort = () => reject(new Error('Connection lost. Check the SD card before retrying.'));
      const data = new FormData();
      data.append('file', file, tools ? 'tools.bin' : 'skerb-reader-update.bin');
      req.send(data);
    });
  }
  el('stage').onsubmit = async event => {
    event.preventDefault();
    const jobs = ['tools', 'reader'].map(role => [role, el(role + 'Bin').files[0]]).filter(pair => pair[1]);
    const status = el('binStatus');
    if (!jobs.length) { status.textContent = 'Choose a firmware file first.'; return; }
    if (jobs.some(([,f]) => !/\.bin$/i.test(f.name) || f.size < 65536 || f.size > 6553600)) {
      status.textContent = 'Choose an X4 Pro .bin file up to 6.25 MiB.'; return;
    }
    if (jobs.reduce((sum, [,f]) => sum + f.size, 0) > free) {
      status.textContent = 'Not enough SD space for staging.'; return;
    }
    const saved = [];
    el('sendBins').disabled = true;
    el('binProgress').hidden = false;
    try {
      for (const [role, file] of jobs) {
        status.textContent = 'Sending ' + role + '…';
        el('binProgress').value = 0;
        await send(role, file);
        saved.push(role);
        el(role + 'Bin').value = '';
      }
      status.textContent = 'Checked and saved ' + saved.join(' and ') + '. Follow the steps below.';
    } catch (err) {
      status.textContent = (saved.length ? 'Already saved ' + saved.join(', ') + '. ' : '') + err.message;
    } finally {
      el('sendBins').disabled = false;
      el('binProgress').hidden = true;
    }
  };
})();
