# Симуляция ткани

Курсовой проект по физике на C++ в Unreal Engine 5.8. Полотно состоит из точек, соединённых пружинами. Оно провисает под собственным весом, реагирует на порывы ветра и огибает сферу.

[Видео демонстрации симуляции на Google Диске](https://drive.google.com/file/d/1ZAdZSL7q9YtJKLXRpEiV1z3Tq9KvJbdY/view?usp=sharing)

## Сборка и запуск на Windows

Понадобятся Unreal Engine 5.8 и Visual Studio 2022 с компонентами «Разработка игр на C++» и Windows SDK.

1. Скачайте проект через **Code → Download ZIP** и распакуйте архив.
2. Щёлкните правой кнопкой мыши по `ClothSimulation.uproject` и выберите **Generate Visual Studio project files**. В Windows 11 команда может быть в меню «Показать дополнительные параметры».
3. Откройте `ClothSimulation.sln` в Visual Studio. Выберите **Development Editor** и **Win64**, затем соберите проект **ClothSimulation**.
4. Откройте `ClothSimulation.uproject`. На карте `Lvl_Baseplate` запустите **Simulate** (Alt + S).

## Что попробовать

Выберите `BP_Cloth` в Outliner. В панели **Details → Cloth** отключите **Wind Enabled**, чтобы увидеть затухание колебаний. Перед следующим запуском включите **Pin Corners Only**, чтобы подвесить полотно за два верхних угла вместо всего верхнего края. Параметр **Stiffness** задаёт жёсткость пружин.

[Код симуляции](Source/ClothSimulation/ClothActor.cpp) · [Параметры модели](Source/ClothSimulation/ClothActor.h)
