const { app, BrowserWindow, ipcMain, Menu, Tray, dialog, shell } = require('electron');
const path = require('path');
const { spawn, exec } = require('child_process');
const Store = require('electron-store');

const store = new Store();
let mainWindow;
let tray;

// Soul Android Engine path
const enginePath = process.platform === 'win32' 
    ? path.join(process.resourcesPath, 'engine', 'soul.exe')
    : path.join(__dirname, '..', '..', '..', 'build', 'linux', 'soul');

function createWindow() {
    mainWindow = new BrowserWindow({
        width: 1400,
        height: 900,
        minWidth: 1200,
        minHeight: 700,
        title: 'Soul Android',
        icon: path.join(__dirname, 'assets', 'icon.png'),
        webPreferences: {
            nodeIntegration: true,
            contextIsolation: false
        },
        frame: false,
        backgroundColor: '#0a0a0f',
        show: false
    });

    mainWindow.loadFile('index.html');

    mainWindow.once('ready-to-show', () => {
        mainWindow.show();
    });

    mainWindow.on('closed', () => {
        mainWindow = null;
    });

    // Create system tray
    createTray();
}

function createTray() {
    tray = new Tray(path.join(__dirname, 'assets', 'tray-icon.png'));
    
    const contextMenu = Menu.buildFromTemplate([
        { label: 'Show Soul Android', click: () => mainWindow.show() },
        { type: 'separator' },
        { label: 'Quick Launch Instance 1', click: () => startInstance(1) },
        { label: 'Quick Launch Instance 2', click: () => startInstance(2) },
        { type: 'separator' },
        { label: 'Stop All Instances', click: () => stopAllInstances() },
        { type: 'separator' },
        { label: 'Exit', click: () => app.quit() }
    ]);

    tray.setToolTip('Soul Android');
    tray.setContextMenu(contextMenu);
    
    tray.on('double-click', () => {
        mainWindow.show();
    });
}

// IPC Handlers for renderer process
ipcMain.handle('get-instances', async () => {
    return store.get('instances', []);
});

ipcMain.handle('create-instance', async (event, config) => {
    const instances = store.get('instances', []);
    const newInstance = {
        id: Date.now(),
        name: config.name,
        state: 'stopped',
        config: {
            cpuCores: config.cpuCores || 4,
            ramMb: config.ramMb || 2048,
            storageGb: config.storageGb || 32,
            width: config.width || 1920,
            height: config.height || 1080,
            dpi: config.dpi || 240,
            graphics: config.graphics || 'opengl',
            androidVersion: config.androidVersion || '11.0'
        },
        created: new Date().toISOString(),
        lastUsed: null
    };
    instances.push(newInstance);
    store.set('instances', instances);
    return newInstance;
});

ipcMain.handle('delete-instance', async (event, id) => {
    const instances = store.get('instances', []);
    const filtered = instances.filter(i => i.id !== id);
    store.set('instances', filtered);
    return filtered;
});

ipcMain.handle('start-instance', async (event, id) => {
    const instances = store.get('instances', []);
    const instance = instances.find(i => i.id === id);
    if (!instance) return { error: 'Instance not found' };
    
    instance.state = 'running';
    instance.lastUsed = new Date().toISOString();
    store.set('instances', instances);
    
    // Start the actual emulator process
    // In real implementation, would call soul.exe --start <id>
    
    return instance;
});

ipcMain.handle('stop-instance', async (event, id) => {
    const instances = store.get('instances', []);
    const instance = instances.find(i => i.id === id);
    if (!instance) return { error: 'Instance not found' };
    
    instance.state = 'stopped';
    store.set('instances', instances);
    
    return instance;
});

ipcMain.handle('get-settings', async () => {
    return store.get('settings', {
        theme: 'dark',
        language: 'en',
        startMinimized: false,
        closeToTray: true,
        checkUpdates: true,
        defaultResolution: '1920x1080',
        defaultRam: 2048,
        defaultCpu: 4
    });
});

ipcMain.handle('save-settings', async (event, settings) => {
    store.set('settings', settings);
    return settings;
});

ipcMain.handle('get-performance', async () => {
    // Return simulated performance data
    return {
        cpuUsage: Math.random() * 30 + 10,
        ramUsage: Math.random() * 500 + 300,
        gpuUsage: Math.random() * 40 + 5,
        fps: 60 + Math.floor(Math.random() * 60),
        networkRx: Math.random() * 1000,
        networkTx: Math.random() * 500
    };
});

ipcMain.handle('window-minimize', () => mainWindow.minimize());
ipcMain.handle('window-maximize', () => {
    if (mainWindow.isMaximized()) {
        mainWindow.unmaximize();
    } else {
        mainWindow.maximize();
    }
});
ipcMain.handle('window-close', () => {
    const settings = store.get('settings', {});
    if (settings.closeToTray) {
        mainWindow.hide();
    } else {
        app.quit();
    }
});

ipcMain.handle('open-external', async (event, url) => {
    shell.openExternal(url);
});

ipcMain.handle('select-file', async (event, options) => {
    const result = await dialog.showOpenDialog(mainWindow, {
        properties: ['openFile'],
        filters: options.filters || [{ name: 'All Files', extensions: ['*'] }]
    });
    return result.filePaths[0];
});

ipcMain.handle('select-folder', async () => {
    const result = await dialog.showOpenDialog(mainWindow, {
        properties: ['openDirectory']
    });
    return result.filePaths[0];
});

function startInstance(id) {
    console.log(`Starting instance ${id}`);
}

function stopAllInstances() {
    console.log('Stopping all instances');
}

app.whenReady().then(createWindow);

app.on('window-all-closed', () => {
    if (process.platform !== 'darwin') {
        app.quit();
    }
});

app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) {
        createWindow();
    }
});
