const ru = {
    title: 'Автобусы Баку',
    search: 'Номер или название',
    loading: 'Загрузка…',
    loadFailed: 'Не удалось загрузить маршруты',
    summary: (routes: number) => `${routes} маршрутов`,
    stops: (count: number) => `Остановок: ${count}`,
    stop: (number: number) => `Остановка ${number}`,
    pathStart: 'Начало пути',
    pathEnd: 'Конец пути',
    openInOsm: 'открыть в OpenStreetMap',
};

export const lang = ru;
