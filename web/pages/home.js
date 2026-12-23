fetch('/api/status').then(r => r.json()).then(data => {
  document.getElementById('version').textContent = data.version || 'N/A';
}).catch(() => {});

(() => {
  const el = id => document.getElementById(id);
  let free;
  // Re-read free space after book uploads and before staging firmware, so the space check is never stale.
  const refreshCapacity = () => fetch('/api/status?capacity=1').then(r => r.json()).then(data => {
    if (Number.isFinite(data.sdFree)) {
      free = data.sdFree;
      el('capacity').textContent = free >= 1073741824 ? (free / 1073741824).toFixed(1) + ' GB' : (free / 1048576).toFixed(0) + ' MB';
    }
  }).catch(() => {});
  refreshCapacity();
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
  // Books: one at a time into /Books (made if missing). The reader skips a name that is already there.
  function sendBook(file) {
    return new Promise((resolve, reject) => {
      const req = new XMLHttpRequest();
      req.open('POST', '/upload?path=' + encodeURIComponent('/Books'));
      req.upload.onprogress = event => {
        if (event.lengthComputable) el('bookProgress').value = 100 * event.loaded / event.total;
      };
      req.onload = () => req.status === 200 ? resolve('sent') :
        /exist/i.test(req.responseText) ? resolve('skipped') : reject(new Error(req.responseText || 'Upload failed'));
      req.onerror = req.onabort = () => reject(new Error('Connection lost.'));
      const data = new FormData();
      data.append('file', file, file.name);
      req.send(data);
    });
  }
  el('books').onsubmit = async event => {
    event.preventDefault();
    const files = Array.from(el('bookFiles').files);
    const status = el('bookStatus');
    if (!files.length) { status.textContent = 'Choose one or more .epub books first.'; return; }
    el('sendBooks').disabled = true;
    el('bookProgress').hidden = false;
    let sent = 0, skipped = 0;
    try {
      const folder = new FormData();
      folder.append('name', 'Books');
      folder.append('path', '/');
      await fetch('/mkdir', {method: 'POST', body: folder}).catch(() => {});
      for (const [i, file] of files.entries()) {
        status.textContent = 'Sending ' + (i + 1) + ' of ' + files.length + ': ' + file.name;
        el('bookProgress').value = 0;
        (await sendBook(file)) === 'sent' ? sent++ : skipped++;
      }
      el('bookFiles').value = '';
      status.textContent = 'Done. Sent ' + sent + (skipped ? ', skipped ' + skipped + ' already on the reader' : '') + '.';
    } catch (err) {
      status.textContent = 'Sent ' + sent + '. Stopped: ' + err.message;
    } finally {
      el('sendBooks').disabled = false;
      el('bookProgress').hidden = true;
      refreshCapacity();
    }
  };

  // Sleep photos go to the folder the sleep screen actually reads (/.sleep or /sleep), made if missing.
  let sleepFolder = '/sleep';
  fetch('/api/status').then(r => r.json()).then(data => {
    if (typeof data.sleepFolder === 'string' && data.sleepFolder.startsWith('/')) sleepFolder = data.sleepFolder;
    el('sleepFolder').textContent = sleepFolder;
  }).catch(() => {}).then(listSleep);
  function sendTo(folder, file, name, bar) {
    return new Promise((resolve, reject) => {
      const req = new XMLHttpRequest();
      req.open('POST', '/upload?path=' + encodeURIComponent(folder));
      req.upload.onprogress = event => {
        if (event.lengthComputable) el(bar).value = 100 * event.loaded / event.total;
      };
      req.onload = () => req.status === 200 ? resolve('sent') :
        /exist/i.test(req.responseText) ? resolve('skipped') : reject(new Error(req.responseText || 'Upload failed'));
      req.onerror = req.onabort = () => reject(new Error('Connection lost.'));
      const data = new FormData();
      data.append('file', file, name);
      req.send(data);
    });
  }
  // The reader shows BMP best. Anything else is cropped to fill 480 x 800 and written as an 8-bit gray BMP here, so
  // the reader never has to decode a phone photo.
  async function toSleepBmp(file) {
    if (/\.bmp$/i.test(file.name)) return file;
    const url = URL.createObjectURL(file);
    try {
      const image = new Image();
      image.src = url;
      await image.decode().catch(() => { throw new Error('This browser cannot open ' + file.name + '.'); });
      const width = 480, height = 800;
      const canvas = document.createElement('canvas');
      canvas.width = width;
      canvas.height = height;
      const ctx = canvas.getContext('2d');
      ctx.fillStyle = '#fff';
      ctx.fillRect(0, 0, width, height);
      ctx.imageSmoothingQuality = 'high';
      const scale = Math.max(width / image.naturalWidth, height / image.naturalHeight);
      const w = image.naturalWidth * scale, h = image.naturalHeight * scale;
      ctx.drawImage(image, (width - w) / 2, (height - h) / 2, w, h);
      const rgba = ctx.getImageData(0, 0, width, height).data;
      const start = 54 + 1024;
      const bytes = new Uint8Array(start + width * height);
      const view = new DataView(bytes.buffer);
      bytes[0] = 0x42; bytes[1] = 0x4d;
      view.setUint32(2, bytes.length, true);
      view.setUint32(10, start, true);
      view.setUint32(14, 40, true);
      view.setInt32(18, width, true);
      view.setInt32(22, height, true);
      view.setUint16(26, 1, true);
      view.setUint16(28, 8, true);
      view.setUint32(34, width * height, true);
      view.setUint32(46, 256, true);
      for (let i = 0; i < 256; i++) bytes.fill(i, 54 + i * 4, 57 + i * 4);
      for (let y = 0; y < height; y++) {
        const out = start + (height - 1 - y) * width;  // BMP rows run bottom up
        for (let x = 0; x < width; x++) {
          const at = (y * width + x) * 4;
          bytes[out + x] = Math.round(rgba[at] * 0.299 + rgba[at + 1] * 0.587 + rgba[at + 2] * 0.114);
        }
      }
      return new Blob([bytes], {type: 'image/bmp'});
    } finally {
      URL.revokeObjectURL(url);
    }
  }
  const bmpName = name => name.replace(/\.[^.]*$/, '') + '.bmp';
  async function post(url, fields) {
    const response = await fetch(url, {method: 'POST', body: new URLSearchParams(fields)});
    if (!response.ok) throw new Error(await response.text());
  }
  const sleepBusy = busy => {
    el('sendSleep').disabled = busy;
    el('sleepProgress').hidden = !busy;
    el('sleepList').querySelectorAll('button').forEach(button => { button.disabled = busy; });
  };
  async function listSleep() {
    const list = el('sleepList');
    const response = await fetch('/api/files?path=' + encodeURIComponent(sleepFolder)).catch(() => null);
    const files = response && response.ok ? await response.json().catch(() => []) : [];
    list.textContent = '';
    for (const item of files) {
      if (item.isDirectory || !/\.(bmp|png)$/i.test(item.name)) continue;
      const row = document.createElement('li');
      const name = document.createElement('span');
      const button = document.createElement('button');
      name.textContent = item.name;
      button.type = 'button';
      button.textContent = 'Replace';
      button.onclick = () => {
        replacing = item.name;
        el('replaceFile').value = '';
        el('replaceFile').click();
      };
      row.append(name, button);
      list.append(row);
    }
  }
  let replacing = '';
  // Sends the new photo first under a spare name, so a lost connection never costs the old one.
  el('replaceFile').onchange = async () => {
    const file = el('replaceFile').files[0];
    const old = replacing;
    if (!file || !old) return;
    const status = el('sleepStatus');
    sleepBusy(true);
    try {
      status.textContent = 'Replacing ' + old + '…';
      const spare = bmpName(old).replace(/\.bmp$/, '-new.bmp');
      if (await sendTo(sleepFolder, await toSleepBmp(file), spare, 'sleepProgress') !== 'sent')
        throw new Error(spare + ' is already in the folder. Remove it in Files first.');
      await post('/delete', {path: sleepFolder + '/' + old});
      await post('/rename', {path: sleepFolder + '/' + spare, name: bmpName(old)});
      status.textContent = 'Done. Replaced ' + old + '.';
    } catch (err) {
      status.textContent = 'Stopped: ' + err.message;
    } finally {
      await listSleep();
      sleepBusy(false);
      refreshCapacity();
    }
  };
  el('sleepForm').onsubmit = async event => {
    event.preventDefault();
    const files = Array.from(el('sleepFiles').files);
    const status = el('sleepStatus');
    if (!files.length) { status.textContent = 'Choose one or more photos first.'; return; }
    sleepBusy(true);
    let sent = 0, skipped = 0;
    try {
      await post('/mkdir', {name: sleepFolder.slice(1), path: '/'}).catch(() => {});
      for (const [i, file] of files.entries()) {
        status.textContent = 'Sending ' + (i + 1) + ' of ' + files.length + ': ' + file.name;
        el('sleepProgress').value = 0;
        const sentNow = await sendTo(sleepFolder, await toSleepBmp(file), bmpName(file.name), 'sleepProgress');
        sentNow === 'sent' ? sent++ : skipped++;
      }
      el('sleepFiles').value = '';
      status.textContent = 'Done. Added ' + sent + (skipped ? ', skipped ' + skipped + ' already there' : '') + '.';
    } catch (err) {
      status.textContent = 'Added ' + sent + '. Stopped: ' + err.message;
    } finally {
      await listSleep();
      sleepBusy(false);
      refreshCapacity();
    }
  };

  // The relic's own light. Remembered by this browser; the rest of the page stays dark.
  const setRelic = lit => {
    el('relic').classList.toggle('lit', lit);
    el('relicLight').setAttribute('aria-pressed', lit);
  };
  setRelic(localStorage.getItem('relicLit') === '1');
  el('relicLight').onclick = () => {
    const lit = !el('relic').classList.contains('lit');
    localStorage.setItem('relicLit', lit ? '1' : '0');
    setRelic(lit);
  };

  el('setClock').onclick = async () => {
    const now = new Date();
    try {
      const response = await fetch('/api/time', {method: 'POST', headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({epoch: Math.round(now.getTime() / 1000), offsetMinutes: -now.getTimezoneOffset()})});
      if (!response.ok) throw new Error(await response.text());
      el('clockStatus').textContent = 'Reader clock set to ' + now.toLocaleTimeString([], {hour: 'numeric', minute: '2-digit'}) + '.';
    } catch (err) {
      el('clockStatus').textContent = 'Clock not set: ' + err.message;
    }
  };

  el('stage').onsubmit = async event => {
    event.preventDefault();
    const jobs = ['tools', 'reader'].map(role => [role, el(role + 'Bin').files[0]]).filter(pair => pair[1]);
    const status = el('binStatus');
    if (!jobs.length) { status.textContent = 'Choose a firmware file first.'; return; }
    if (jobs.some(([,f]) => !/\.bin$/i.test(f.name) || f.size < 65536 || f.size > 6553600)) {
      status.textContent = 'Choose an X4 Pro .bin file up to 6.25 MiB.'; return;
    }
    await refreshCapacity();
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
      status.textContent = 'Checked and saved ' + saved.join(' and ') + '. Now do steps 2 and 3.';
    } catch (err) {
      status.textContent = (saved.length ? 'Already saved ' + saved.join(', ') + '. ' : '') + err.message;
    } finally {
      el('sendBins').disabled = false;
      el('binProgress').hidden = true;
    }
  };
})();
