const path = require('node:path')
const fs = require('node:fs')
const {execFileSync} = require('node:child_process')
process.chdir(__dirname)
require('./build.cjs')
// Microsoft.Web.WebView2 1.0.4402.50 from NuGet
const sdk = process.argv[2] || 'wvsdk'
const lib = path.join(sdk, 'lib/net462')
const compiler = path.join(process.env.WINDIR, 'Microsoft.NET/Framework64/v4.0.30319/csc.exe')
const managed = ['Core','WinForms'].map(name => path.join(lib, 'Microsoft.Web.WebView2.'+name+'.dll'))
const resources = [...managed, path.join(sdk,'runtimes/win-x64/native/WebView2Loader.dll'),
    path.join(sdk,'LICENSE.txt'),path.join(sdk,'NOTICE.txt')]
execFileSync(compiler, [
    '/nologo','/target:winexe','/platform:x64','/optimize+','/win32icon:Abyss.ico','/out:Abyss.exe',
    '/r:System.Windows.Forms.dll','/r:System.Drawing.dll',...managed.map(file=>'/r:'+file),
    ...resources.map(file=>'/resource:'+file+','+path.basename(file)),
    '/resource:Abyss.html,Game','Desktop.cs'
],{stdio:'inherit'})
