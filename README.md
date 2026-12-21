# Abyss 1.1 · Край Бездны

В версии 1.1 обновлены меню, боевой интерфейс и инвентарь. Нажмите I и переключайте вкладки стрелками ← и →. Подсказки по управлению доступны в паузе (P).

[Скачать Abyss.exe для Windows x64](https://github.com/metsut/abyss-fieldnotes/raw/refs/heads/build/Abyss.exe) · [Скачать ZIP](https://github.com/metsut/abyss-fieldnotes/archive/refs/heads/build.zip) · [Ветка build](https://github.com/metsut/abyss-fieldnotes/tree/build)

Распакуйте ZIP и откройте Abyss.html в Edge или Chrome на компьютере. Интернет и учётная запись для игры не нужны.

На каждом из пяти слоёв зачистите от 2 до 4 волн. Раз в минуту приходит новая группа. В зачёт идёт только группа, всех врагов которой вы победили. Когда появится белый ромб, подойдите к арке и нажмите E. Усиления сохраняются до конца забега.

WASD — движение, Shift — бег, V — камера, ЛКМ — клинок, Q — бумеранги, пробел — конус, R — семя порчи, I — инвентарь, P — пауза, Tab — курсор.

## Ветка source

- Web содержит исходники браузерной версии и модели для рендера.
- Models содержит статические OBJ и материалы.
- Unreal содержит отдельный проект UE 5.8. Инструкции и ограничения описаны в [README-RU](Unreal/README-RU.md). Сборка UE не проверена.

Для сборки браузерной версии из корня ветки source выполните команды с Node.js 24. Внешних зависимостей нет.

```sh
node build.cjs
node test.cjs
```

Первая команда создаёт Abyss.html, вторая проверяет механику игры.

## Windows x64

Desktop.cs и Abyss.ico используются для сборки приложения с WebView2. После сборки HTML распакуйте [Microsoft.Web.WebView2 1.0.4402.50](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4402.50) из NuGet в папку wvsdk в корне проекта. Запустите в PowerShell следующую команду с компилятором .NET Framework 4.x.

```powershell
& "$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /win32icon:Abyss.ico /out:Abyss.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:wvsdk/lib/net462/Microsoft.Web.WebView2.Core.dll /r:wvsdk/lib/net462/Microsoft.Web.WebView2.WinForms.dll /resource:wvsdk/lib/net462/Microsoft.Web.WebView2.Core.dll,Microsoft.Web.WebView2.Core.dll /resource:wvsdk/lib/net462/Microsoft.Web.WebView2.WinForms.dll,Microsoft.Web.WebView2.WinForms.dll /resource:wvsdk/runtimes/win-x64/native/WebView2Loader.dll,WebView2Loader.dll /resource:Abyss.html,Game Desktop.cs
```

Для проверки запустите Abyss.exe с аргументом --self-test. Код выхода 0 означает успех. При распространении приложите LICENSE.txt и NOTICE.txt из пакета WebView2, как в каталоге ThirdParty ветки build.
