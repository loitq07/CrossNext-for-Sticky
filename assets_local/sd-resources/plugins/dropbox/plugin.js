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
      '.cp-cloud-sub{font-size:0.8rem;opacity:0.75;margin-top:4px;}';
    document.head.appendChild(style);
  }

  CrossPoint.registerPlugin(async function (container, api) {
    ensureStyle();
    var cfg = (await readJsonSafe(api.pluginFile('config.json'))) || {};
    var tok = (await readJsonSafe(api.pluginFile('token.json'))) || {};

    var hasConfig = Boolean(cfg.client_id && cfg.client_secret);
    var hasRefresh = Boolean(tok.refresh_token);
    var hasAccess = Boolean(tok.access_token);
    var badgeText = hasRefresh && hasConfig
      ? 'Đã kết nối (tự gia hạn)'
      : hasAccess
        ? 'Đã có token (4 giờ)'
        : 'Chưa cấu hình';
    var badgeClass = (hasRefresh && hasConfig) || hasAccess ? 'ok' : 'warn';

    container.innerHTML =
      '<div class="cp-cloud-head">' +
        '<h2 class="cp-cloud-title">Dropbox</h2>' +
        '<span class="cp-cloud-badge ' + badgeClass + '" id="dbx-badge">' + esc(badgeText) + '</span>' +
      '</div>' +
      '<details class="cp-cloud-guide" ' + (badgeClass === 'warn' ? 'open' : '') + '>' +
        '<summary>Hướng dẫn thiết lập nhanh (làm 1 lần — tự động gia hạn)</summary>' +
        '<ol>' +
          '<li>Vào <a href="https://www.dropbox.com/developers/apps" target="_blank" rel="noopener">Dropbox App Console</a> → nhấn <b>Create app</b>.</li>' +
          '<li>Chọn <b>Scoped access</b> → <b>Full Dropbox</b> (hoặc <b>App folder</b> nếu chỉ dùng 1 thư mục riêng) → đặt tên app → <b>Create app</b>.</li>' +
          '<li>Mở tab <b>Permissions</b> → bật <code>files.metadata.read</code> và <code>files.content.read</code> → nhấn <b>Submit</b> ở cuối trang (bắt buộc trước khi lấy mã).</li>' +
          '<li>Mở tab <b>Settings</b> → copy <b>App key</b> và <b>App secret</b> điền vào 2 ô bên dưới.</li>' +
          '<li>Nhấn <b>1. Mở trang cấp quyền Dropbox</b> → bấm <b>Continue / Allow</b> để lấy mã xác thực, dán vào ô Mã xác thực rồi nhấn <b>2. Đổi mã &amp; Lưu cấu hình</b>.</li>' +
        '</ol>' +
      '</details>' +
      '<div class="cp-cloud-field">' +
        '<label for="dbx-id">App Key (client_id)</label>' +
        '<input id="dbx-id" type="text" placeholder="Ví dụ: abcd1234efgh5678" value="' + esc(cfg.client_id) + '">' +
      '</div>' +
      '<div class="cp-cloud-field">' +
        '<label for="dbx-secret">App Secret (client_secret)</label>' +
        '<input id="dbx-secret" type="password" placeholder="Nhập App Secret" value="' + esc(cfg.client_secret) + '">' +
      '</div>' +
      '<div class="cp-cloud-field">' +
        '<label for="dbx-dest">Thư mục tải sách trên thẻ SD (tuỳ chọn)</label>' +
        '<input id="dbx-dest" type="text" placeholder="/books/Dropbox" value="' + esc(cfg.dest_dir) + '">' +
      '</div>' +
      '<div class="cp-cloud-actions">' +
        '<button type="button" class="cp-cloud-btn primary" id="dbx-auth-btn">1. Mở trang cấp quyền Dropbox</button>' +
        '<button type="button" class="cp-cloud-btn" id="dbx-save-cfg-btn">Chỉ lưu config.json</button>' +
      '</div>' +
      '<div class="cp-cloud-field" style="margin-top:12px;">' +
        '<label for="dbx-code">Mã xác thực Dropbox (Authorization Code)</label>' +
        '<input id="dbx-code" type="text" placeholder="Dán mã nhận được từ Dropbox vào đây">' +
      '</div>' +
      '<div class="cp-cloud-actions">' +
        '<button type="button" class="cp-cloud-btn success" id="dbx-exchange-btn">2. Đổi mã &amp; Lưu cấu hình</button>' +
        ((hasAccess || hasRefresh) ? '<button type="button" class="cp-cloud-btn danger" id="dbx-reset-btn">Xoá phiên đăng nhập</button>' : '') +
      '</div>' +
      '<details class="cp-cloud-guide" style="margin-top:12px;margin-bottom:0;">' +
        '<summary>Tuỳ chọn khác: Dán Token thủ công (Access / Refresh Token)</summary>' +
        '<div class="cp-cloud-field" style="margin-top:8px;">' +
          '<label for="dbx-acc">Access Token (nếu dùng nút Generate, hết hạn sau 4 giờ)</label>' +
          '<input id="dbx-acc" type="password" placeholder="sl...." value="' + esc(tok.access_token) + '">' +
        '</div>' +
        '<div class="cp-cloud-field">' +
          '<label for="dbx-ref">Refresh Token (tuỳ chọn)</label>' +
          '<input id="dbx-ref" type="password" placeholder="" value="' + esc(tok.refresh_token) + '">' +
        '</div>' +
        '<button type="button" class="cp-cloud-btn" id="dbx-save-tok-btn">Lưu token thủ công</button>' +
      '</details>' +
      '<div class="cp-cloud-msg" id="dbx-msg"></div>' +
      '<div class="cp-cloud-sub">Sau khi lưu xong, mở <b>Plugin → Dropbox</b> trên máy đọc sách để duyệt và tải sách về <code>/books/Dropbox/</code>.</div>';

    var elId = container.querySelector('#dbx-id');
    var elSecret = container.querySelector('#dbx-secret');
    var elDest = container.querySelector('#dbx-dest');
    var elCode = container.querySelector('#dbx-code');
    var elAcc = container.querySelector('#dbx-acc');
    var elRef = container.querySelector('#dbx-ref');
    var elBadge = container.querySelector('#dbx-badge');
    var elMsg = container.querySelector('#dbx-msg');

    function showMsg(text, ok) {
      elMsg.textContent = text;
      elMsg.className = 'cp-cloud-msg ' + (ok ? 'ok' : 'err');
    }

    function buildConfigJson() {
      var out = {
        client_id: elId.value.trim(),
        client_secret: elSecret.value.trim()
      };
      var dest = elDest.value.trim();
      if (dest) out.dest_dir = dest;
      return JSON.stringify(out, null, 2) + '\n';
    }

    container.querySelector('#dbx-auth-btn').onclick = function () {
      var cid = elId.value.trim();
      if (!cid) {
        showMsg('Vui lòng nhập App Key (client_id) trước.', false);
        elId.focus();
        return;
      }
      var url = 'https://www.dropbox.com/oauth2/authorize?client_id=' +
        encodeURIComponent(cid) + '&response_type=code&token_access_type=offline';
      window.open(url, '_blank', 'noopener');
      showMsg('Đã mở trang Dropbox. Nhấn Continue → Allow rồi copy mã dán vào ô Bước 2.', true);
    };

    container.querySelector('#dbx-save-cfg-btn').onclick = async function () {
      try {
        await api.writeFile('config.json', toBase64(buildConfigJson()));
        showMsg('Đã lưu config.json lên thẻ nhớ.', true);
      } catch (e) {
        showMsg('Lỗi lưu config.json: ' + e.message, false);
      }
    };

    container.querySelector('#dbx-exchange-btn').onclick = async function () {
      var cid = elId.value.trim();
      var secret = elSecret.value.trim();
      var code = elCode.value.trim();
      if (!cid || !secret) {
        showMsg('Vui lòng nhập đủ App Key và App Secret.', false);
        return;
      }
      if (!code) {
        showMsg('Vui lòng dán Authorization Code từ Dropbox.', false);
        elCode.focus();
        return;
      }
      var btn = container.querySelector('#dbx-exchange-btn');
      btn.disabled = true;
      showMsg('Đang đổi mã lấy token...', true);
      try {
        var formBody =
          'code=' + encodeURIComponent(code) +
          '&grant_type=authorization_code' +
          '&client_id=' + encodeURIComponent(cid) +
          '&client_secret=' + encodeURIComponent(secret);
        var data = null;
        try {
          var direct = await fetch('https://api.dropboxapi.com/oauth2/token', {
            method: 'POST',
            headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
            body: formBody
          });
          data = await direct.json();
          if (!direct.ok) throw new Error(data.error_description || data.error || ('HTTP ' + direct.status));
        } catch (browserErr) {
          var relayed = await api.relay(
            'POST',
            'https://api.dropboxapi.com/oauth2/token',
            { 'Content-Type': 'application/x-www-form-urlencoded' },
            formBody
          );
          var parsed = JSON.parse(relayed.body || '{}');
          if (relayed.status < 200 || relayed.status >= 300) {
            throw new Error(parsed.error_description || parsed.error || browserErr.message || ('HTTP ' + relayed.status));
          }
          data = parsed;
        }
        if (!data || !data.access_token) throw new Error('Không nhận được access_token từ Dropbox.');

        await api.writeFile('config.json', toBase64(buildConfigJson()));
        var tokenPayload = {
          access_token: data.access_token,
          refresh_token: data.refresh_token || ''
        };
        await api.writeFile('token.json', toBase64(JSON.stringify(tokenPayload, null, 2) + '\n'));
        elAcc.value = tokenPayload.access_token;
        elRef.value = tokenPayload.refresh_token;
        elCode.value = '';
        elBadge.textContent = tokenPayload.refresh_token ? 'Đã kết nối (tự gia hạn)' : 'Đã có token (4 giờ)';
        elBadge.className = 'cp-cloud-badge ok';
        showMsg('Thành công! Đã lưu config.json và token.json. Giờ bạn có thể mở Plugin → Dropbox trên máy đọc sách.', true);
      } catch (e) {
        showMsg('Đổi mã thất bại: ' + e.message, false);
      } finally {
        btn.disabled = false;
      }
    };

    container.querySelector('#dbx-save-tok-btn').onclick = async function () {
      var acc = elAcc.value.trim();
      var ref = elRef.value.trim();
      if (!acc && !ref) {
        showMsg('Vui lòng nhập Access Token hoặc Refresh Token.', false);
        return;
      }
      try {
        if (elId.value.trim() && elSecret.value.trim()) {
          await api.writeFile('config.json', toBase64(buildConfigJson()));
        }
        await api.writeFile('token.json', toBase64(JSON.stringify({ access_token: acc, refresh_token: ref }, null, 2) + '\n'));
        elBadge.textContent = ref && elId.value.trim() ? 'Đã kết nối (tự gia hạn)' : 'Đã có token (4 giờ)';
        elBadge.className = 'cp-cloud-badge ok';
        showMsg('Đã lưu token.json lên thẻ nhớ.', true);
      } catch (e) {
        showMsg('Lỗi lưu token.json: ' + e.message, false);
      }
    };

    var resetBtn = container.querySelector('#dbx-reset-btn');
    if (resetBtn) {
      resetBtn.onclick = async function () {
        try {
          await api.writeFile('token.json', toBase64('{}\n'));
          elAcc.value = '';
          elRef.value = '';
          elBadge.textContent = 'Chưa cấu hình';
          elBadge.className = 'cp-cloud-badge warn';
          showMsg('Đã xoá phiên đăng nhập Dropbox.', true);
        } catch (e) {
          showMsg('Lỗi xoá token: ' + e.message, false);
        }
      };
    }
  });
})();
