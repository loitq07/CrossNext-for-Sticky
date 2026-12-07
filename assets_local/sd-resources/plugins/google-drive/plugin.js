(function () {
  function toBase64(str) {
    var bytes = new TextEncoder().encode(str);
    var bin = '';
    for (var i = 0; i < bytes.length; i++) bin += String.fromCharCode(bytes[i]);
    return btoa(bin);
  }

  function esc(str) {
    return String(str || '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  async function readJsonSafe(url) {
    try {
      var r = await fetch(url, { cache: 'no-store' });
      if (!r.ok) return null;
      return await r.json();
    } catch (_) {
      return null;
    }
  }

  function ensureStyle() {
    if (document.getElementById('cp-cloud-plugin-style')) return;
    var style = document.createElement('style');
    style.id = 'cp-cloud-plugin-style';
    style.textContent =
      '.cp-cloud-head{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap;margin-bottom:12px;}' +
      '.cp-cloud-title{margin:0;font-size:1.05rem;font-weight:700;display:flex;align-items:center;gap:8px;}' +
      '.cp-cloud-badge{font-size:0.75rem;font-weight:600;padding:3px 9px;border-radius:999px;border:1px solid rgba(127,127,127,0.3);}' +
      '.cp-cloud-badge.ok{background:rgba(16,185,129,0.14);color:#10b981;border-color:rgba(16,185,129,0.35);}' +
      '.cp-cloud-badge.warn{background:rgba(245,158,11,0.14);color:#f59e0b;border-color:rgba(245,158,11,0.35);}' +
      '.cp-cloud-guide{border:1px solid rgba(127,127,127,0.25);border-radius:8px;padding:10px 12px;margin-bottom:14px;background:rgba(127,127,127,0.06);font-size:0.875rem;line-height:1.5;}' +
      '.cp-cloud-guide summary{cursor:pointer;font-weight:600;user-select:none;}' +
      '.cp-cloud-guide ol{margin:8px 0 0 18px;padding:0;}' +
      '.cp-cloud-guide li{margin:4px 0;}' +
      '.cp-cloud-guide code{padding:1px 5px;border-radius:4px;background:rgba(127,127,127,0.16);font-family:ui-monospace,monospace;font-size:0.82em;word-break:break-all;}' +
      '.cp-cloud-field{margin-bottom:10px;}' +
      '.cp-cloud-field label{display:block;font-size:0.825rem;font-weight:600;margin-bottom:4px;opacity:0.85;}' +
      '.cp-cloud-field input{width:100%;padding:8px 10px;border:1px solid rgba(127,127,127,0.35);border-radius:6px;background:transparent;color:inherit;font-size:0.9rem;box-sizing:border-box;}' +
      '.cp-cloud-actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px;}' +
      '.cp-cloud-btn{padding:8px 14px;border-radius:6px;border:1px solid rgba(127,127,127,0.35);background:transparent;color:inherit;font-size:0.85rem;font-weight:600;cursor:pointer;}' +
      '.cp-cloud-btn.primary{background:#0866d9;border-color:#0866d9;color:#fff;}' +
      '.cp-cloud-btn.success{background:#10b981;border-color:#10b981;color:#fff;}' +
      '.cp-cloud-btn.danger{color:#ef4444;border-color:rgba(239,68,68,0.4);}' +
      '.cp-cloud-btn:disabled{opacity:0.55;cursor:not-allowed;}' +
      '.cp-cloud-msg{margin-top:10px;padding:8px 10px;border-radius:6px;font-size:0.85rem;display:none;}' +
      '.cp-cloud-msg.ok{display:block;background:rgba(16,185,129,0.14);color:#10b981;border:1px solid rgba(16,185,129,0.35);}' +
      '.cp-cloud-msg.err{display:block;background:rgba(239,68,68,0.14);color:#ef4444;border:1px solid rgba(239,68,68,0.35);}' +
      '.cp-cloud-sub{font-size:0.8rem;opacity:0.75;margin-top:6px;}';
    document.head.appendChild(style);
  }

  CrossPoint.registerPlugin(async function (container, api) {
    ensureStyle();
    var cfg = (await readJsonSafe(api.pluginFile('config.json'))) || {};
    var tok = (await readJsonSafe(api.pluginFile('token.json'))) || {};

    var hasConfig = Boolean(cfg.client_id && cfg.client_secret);
    var hasToken = Boolean(tok.access_token || tok.refresh_token);
    var badgeText = hasConfig && hasToken
      ? 'Đã đăng nhập'
      : hasConfig
        ? 'Đã cấu hình (chờ quét QR trên máy)'
        : 'Chưa cấu hình';
    var badgeClass = hasConfig && hasToken ? 'ok' : 'warn';

    container.innerHTML =
      '<div class="cp-cloud-head">' +
        '<h2 class="cp-cloud-title">Google Drive</h2>' +
        '<span class="cp-cloud-badge ' + badgeClass + '" id="gd-badge">' + esc(badgeText) + '</span>' +
      '</div>' +
      '<details class="cp-cloud-guide" ' + (!hasConfig ? 'open' : '') + '>' +
        '<summary>Hướng dẫn thiết lập Google Cloud (làm 1 lần — miễn phí)</summary>' +
        '<ol>' +
          '<li>Vào <a href="https://console.cloud.google.com/" target="_blank" rel="noopener">Google Cloud Console</a> → tạo <b>New Project</b> → vào <b>APIs &amp; Services → Library</b> → tìm <b>Google Drive API</b> và nhấn <b>Enable</b>.</li>' +
          '<li>Vào <b>Google Auth Platform / OAuth consent screen</b> → chọn <b>External</b> (giữ nguyên chế độ <b>Testing</b>, không cần Publish).</li>' +
          '<li><b>QUAN TRỌNG:</b> Trong mục <b>Audience / Test users</b> → nhấn <b>+ Add users</b> và thêm đúng <b>Gmail</b> của bạn (nếu bỏ qua sẽ bị lỗi <code>403: access_denied</code>).</li>' +
          '<li>Trong mục <b>Data Access / Scopes</b> → thêm quyền <code>https://www.googleapis.com/auth/drive.readonly</code>.</li>' +
          '<li>Vào <b>Clients / Credentials → Create Credentials → OAuth client ID</b> → Application type <b>bắt buộc chọn <code>TVs and Limited Input devices</code></b> → copy <b>Client ID</b> và <b>Client Secret</b> điền vào bên dưới rồi nhấn <b>Lưu cấu hình</b>.</li>' +
          '<li>Mở <b>Plugin → Google Drive</b> trên máy đọc sách → quét mã QR bằng điện thoại để hoàn tất đăng nhập (tự lưu <code>token.json</code>).</li>' +
        '</ol>' +
      '</details>' +
      '<div class="cp-cloud-field">' +
        '<label for="gd-id">Client ID</label>' +
        '<input id="gd-id" type="text" placeholder="1234567890-xxxx.apps.googleusercontent.com" value="' + esc(cfg.client_id) + '">' +
      '</div>' +
      '<div class="cp-cloud-field">' +
        '<label for="gd-secret">Client Secret</label>' +
        '<input id="gd-secret" type="password" placeholder="GOCSPX-..." value="' + esc(cfg.client_secret) + '">' +
      '</div>' +
      '<div class="cp-cloud-field">' +
        '<label for="gd-dest">Thư mục tải sách trên thẻ SD (tuỳ chọn)</label>' +
        '<input id="gd-dest" type="text" placeholder="/books/GoogleDrive" value="' + esc(cfg.dest_dir) + '">' +
      '</div>' +
      '<div class="cp-cloud-actions">' +
        '<button type="button" class="cp-cloud-btn primary" id="gd-save-btn">Lưu cấu hình</button>' +
        (hasToken ? '<button type="button" class="cp-cloud-btn danger" id="gd-reset-btn">Xoá phiên đăng nhập (đổi tài khoản)</button>' : '') +
      '</div>' +
      '<div class="cp-cloud-msg" id="gd-msg"></div>' +
      '<div class="cp-cloud-sub">Sau khi lưu, mở <b>Plugin → Google Drive</b> trên máy đọc sách để quét mã QR đăng nhập. Sách tải về lưu tại <code>/books/GoogleDrive/</code>.</div>';

    var elId = container.querySelector('#gd-id');
    var elSecret = container.querySelector('#gd-secret');
    var elDest = container.querySelector('#gd-dest');
    var elBadge = container.querySelector('#gd-badge');
    var elMsg = container.querySelector('#gd-msg');

    function showMsg(text, ok) {
      elMsg.textContent = text;
      elMsg.className = 'cp-cloud-msg ' + (ok ? 'ok' : 'err');
    }

    container.querySelector('#gd-save-btn').onclick = async function () {
      var cid = elId.value.trim();
      var secret = elSecret.value.trim();
      if (!cid || !secret) {
        showMsg('Vui lòng nhập đủ Client ID và Client Secret.', false);
        return;
      }
      var btn = container.querySelector('#gd-save-btn');
      btn.disabled = true;
      try {
        var out = {
          client_id: cid,
          client_secret: secret
        };
        var dest = elDest.value.trim();
        if (dest) out.dest_dir = dest;
        await api.writeFile('config.json', toBase64(JSON.stringify(out, null, 2) + '\n'));
        elBadge.textContent = hasToken ? 'Đã đăng nhập' : 'Đã cấu hình (chờ quét QR trên máy)';
        elBadge.className = hasToken ? 'cp-cloud-badge ok' : 'cp-cloud-badge warn';
        showMsg('Đã lưu config.json! Giờ hãy mở Plugin → Google Drive trên máy đọc sách để quét mã QR đăng nhập.', true);
      } catch (e) {
        showMsg('Lỗi lưu config.json: ' + e.message, false);
      } finally {
        btn.disabled = false;
      }
    };

    var resetBtn = container.querySelector('#gd-reset-btn');
    if (resetBtn) {
      resetBtn.onclick = async function () {
        try {
          await api.writeFile('token.json', toBase64('{}\n'));
          hasToken = false;
          elBadge.textContent = (elId.value.trim() && elSecret.value.trim()) ? 'Đã cấu hình (chờ quét QR trên máy)' : 'Chưa cấu hình';
          elBadge.className = 'cp-cloud-badge warn';
          showMsg('Đã xoá phiên đăng nhập. Mở lại Google Drive trên máy đọc sách để quét QR tài khoản mới.', true);
        } catch (e) {
          showMsg('Lỗi xoá token: ' + e.message, false);
        }
      };
    }
  });
})();
