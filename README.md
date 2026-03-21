 **ToDo List**
 ## Функционал:
 - Хранит список задач;
 - Автоматическое обновление списка каждые 5 секунд;
 - Добавляет задачу по кнопке;
 - Удаляет задачу по кнопке;
 - Помечает задачу выполненной по кнопке;

### Как запустить?
**1)** Скачать библиотеку Asio для работы с сервером:
[Ссылка на сайт](https://think-async.com/Asio/).

**1.1)** Распаковать `asio-1.36.0/include` в `ToDoProject/asio/`

    
**2)** В папке `ToDoProject/server` открыть командную строку и вставить команду:
`g++ -std=c++17 -DASIO_STANDALONE -DASIO_DISABLE_IOCP -D_WIN32_WINNT=0x0A00 -I../asio server.cpp -pthread -lws2_32 -o server`

Если пишет, что «g++ не является внутренней или внешней командой», попробуйте ввести команды:

`"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"`

`cl /EHsc /std:c++17 /D ASIO_STANDALONE /I "../asio" server.cpp /link ws2_32.lib`

**2.2)** Запустить `server.exe` и не закрывать.

Если Вы сделали все правильно будет виден текст: ***Server started on port .....***



