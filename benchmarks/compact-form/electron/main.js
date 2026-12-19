const { app, BrowserWindow } = require('electron');
let window;
app.whenReady().then(() => {
    window = new BrowserWindow({width: 960, height: 620, useContentSize: true,
        autoHideMenuBar: true, backgroundColor: '#202830', show: false});
    window.removeMenu();
    window.once('ready-to-show', () => window.show());
    window.loadFile('form.html');
});
app.on('window-all-closed', () => app.quit());
