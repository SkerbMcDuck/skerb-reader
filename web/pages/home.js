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

  // Sleep pictures go to the folder the sleep screen actually reads (/.sleep or /sleep), made if missing.
  let sleepFolder = '/sleep';
  fetch('/api/status').then(r => r.json()).then(data => {
    if (typeof data.sleepFolder === 'string' && data.sleepFolder.startsWith('/')) sleepFolder = data.sleepFolder;
    el('sleepFolder').textContent = sleepFolder;
  }).catch(() => {});
  function sendTo(folder, file, bar) {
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
      data.append('file', file, file.name);
      req.send(data);
    });
  }
  el('sleepForm').onsubmit = async event => {
    event.preventDefault();
    const files = Array.from(el('sleepFiles').files);
    const status = el('sleepStatus');
    if (!files.length) { status.textContent = 'Choose one or more .bmp or .png pictures first.'; return; }
    el('sendSleep').disabled = true;
    el('sleepProgress').hidden = false;
    let sent = 0, skipped = 0;
    try {
      const folder = new FormData();
      folder.append('name', sleepFolder.slice(1));
      folder.append('path', '/');
      await fetch('/mkdir', {method: 'POST', body: folder}).catch(() => {});
      for (const [i, file] of files.entries()) {
        status.textContent = 'Sending ' + (i + 1) + ' of ' + files.length + ': ' + file.name;
        el('sleepProgress').value = 0;
        (await sendTo(sleepFolder, file, 'sleepProgress')) === 'sent' ? sent++ : skipped++;
      }
      el('sleepFiles').value = '';
      status.textContent = 'Done. Added ' + sent + (skipped ? ', skipped ' + skipped + ' already there' : '') + '.';
    } catch (err) {
      status.textContent = 'Added ' + sent + '. Stopped: ' + err.message;
    } finally {
      el('sendSleep').disabled = false;
      el('sleepProgress').hidden = true;
      refreshCapacity();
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
