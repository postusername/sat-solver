#!/usr/bin/env python3
"""
SAT Solver Benchmarking Script

Скрипт для автоматического скачивания SATLIB бенчмарков, запуска SAT-солвера
на всех инстансах, сбора статистики и построения графиков производительности и точности.
"""

import argparse
import os
import re
import subprocess
import sys
import tarfile
import tempfile
import time
from pathlib import Path
from typing import Dict, List, Tuple, Optional
from urllib.parse import urljoin

import matplotlib.pyplot as plt
import numpy as np
import requests


class SATSolverBenchmark:
    def __init__(self, solver_path: str, output_dir: str, timeout: int = 30):
        self.solver_path = solver_path
        self.output_dir = Path(output_dir)
        self.timeout = timeout
        self.results: List[Dict] = []

        self.output_dir.mkdir(parents=True, exist_ok=True)
        plt.rcParams['font.family'] = 'DejaVu Sans'
        
    def download_and_extract(self, dataset: str, temp_dir: str) -> str:
        """Скачивает и распаковывает архив с SATLIB."""
        url = f"https://www.cs.ubc.ca/~hoos/SATLIB/Benchmarks/SAT/RND3SAT/{dataset}.tar.gz"
        archive_path = os.path.join(temp_dir, f"{dataset}.tar.gz")
        
        print(f"Скачивание {dataset}...")
        response = requests.get(url, stream=True)
        response.raise_for_status()
        
        with open(archive_path, 'wb') as f:
            for chunk in response.iter_content(chunk_size=8192):
                f.write(chunk)

        extract_dir = os.path.join(temp_dir, dataset)
        os.makedirs(extract_dir, exist_ok=True)
        
        with tarfile.open(archive_path, 'r:gz') as tar:
            tar.extractall(extract_dir)
        
        return extract_dir
    
    def parse_solver_output(self, output: str) -> Tuple[Optional[bool], Optional[float]]:
        """Парсит вывод солвера, извлекает результат и время."""
    
        clean_output = re.sub(r'\x1b\[[0-9;]*m', '', output)
        result_match = re.search(r'Result:\s*(SAT|UNSAT)', clean_output)
        result = None
        if result_match:
            result = result_match.group(1) == 'SAT'

        time_match = re.search(r'Time:\s*([\d.]+)\s*ms', clean_output)
        time_ms = None
        if time_match:
            time_ms = float(time_match.group(1))
        
        return result, time_ms
    
    def run_solver(self, cnf_file: str, solver_type: str, 
                   max_iter: int = 1000, alpha: float = 0.3, seed: int = 42) -> Dict:
        """Запускает солвер на одном CNF файле."""
        cmd = [self.solver_path, cnf_file, '--solver', solver_type]
        
        if solver_type == 'grasp':
            cmd.extend(['--max-iter', str(max_iter), '--alpha', str(alpha), '--seed', str(seed)])
        
        try:
            result = subprocess.run(
                cmd, 
                capture_output=True, 
                text=True, 
                timeout=self.timeout,
                cwd=os.path.dirname(self.solver_path)
            )
            
            solver_result, time_ms = self.parse_solver_output(result.stdout)
            
            return {
                'result': solver_result,
                'time_ms': time_ms,
                'timeout': False,
                'error': result.stderr if result.returncode != 0 else None
            }
            
        except subprocess.TimeoutExpired:
            return {
                'result': None,
                'time_ms': None,
                'timeout': True,
                'error': f'Timeout after {self.timeout}s'
            }
        except Exception as e:
            return {
                'result': None,
                'time_ms': None,
                'timeout': False,
                'error': str(e)
            }
    
    def process_dataset(self, dataset: str, expected_type: str, 
                       solver_type: str, max_iter: int = 1000, 
                       alpha: float = 0.3, seed: int = 42) -> List[Dict]:
        """Обрабатывает один датасет."""
        print(f"\n{'='*60}")
        print(f"Обработка датасета: {dataset}")
        print(f"Ожидаемый тип: {expected_type.upper()}")
        print(f"{'='*60}")
        
        with tempfile.TemporaryDirectory() as temp_dir:
            extract_dir = self.download_and_extract(dataset, temp_dir)
            cnf_files = []
            for root, dirs, files in os.walk(extract_dir):
                for file in files:
                    if file.endswith('.cnf'):
                        cnf_files.append(os.path.join(root, file))
            
            cnf_files.sort()
            print(f"Найдено {len(cnf_files)} CNF файлов")
            
            dataset_results = []
            solved_count = 0
            total_time = 0.0
            
            for i, cnf_file in enumerate(cnf_files, 1):
                print(f"Обработка {i}/{len(cnf_files)}: {os.path.basename(cnf_file)}", end=" ... ")
                
                result = self.run_solver(cnf_file, solver_type, max_iter, alpha, seed)
                vars_count = self.extract_vars_count(cnf_file)
                
                record = {
                    'dataset': dataset,
                    'vars': vars_count,
                    'type': expected_type,
                    'time_ms': result['time_ms'],
                    'expected': expected_type == 'sat',
                    'actual': result['result'],
                    'timeout': result['timeout'],
                    'error': result['error']
                }
                
                dataset_results.append(record)
                
                if result['timeout']:
                    print("TIMEOUT")
                elif result['result'] is not None:
                    solved_count += 1
                    if result['time_ms']:
                        total_time += result['time_ms']
                    print(f"OK ({result['time_ms']:.2f}ms)" if result['time_ms'] else "OK")
                else:
                    print("ERROR")
            
            avg_time = total_time / solved_count if solved_count > 0 else 0
            print(f"\nСтатистика для {dataset}:")
            print(f"  Решено: {solved_count}/{len(cnf_files)} ({solved_count/len(cnf_files)*100:.1f}%)")
            print(f"  Среднее время: {avg_time:.2f}ms")
            self.plot_histogram(dataset, dataset_results)
            
            return dataset_results
    
    def extract_vars_count(self, cnf_file: str) -> int:
        """Извлекает количество переменных из CNF файла."""
        try:
            with open(cnf_file, 'r') as f:
                for line in f:
                    if line.startswith('p cnf'):
                        parts = line.split()
                        return int(parts[2])
        except:
            pass
        return 0
    
    def plot_histogram(self, dataset: str, results: List[Dict]):
        """Строит гистограмму времени решения для датасета."""
        times = [r['time_ms'] for r in results if r['time_ms'] is not None and not r['timeout']]
        
        if not times:
            print(f"Нет данных для гистограммы {dataset}")
            return
        
        plt.figure(figsize=(10, 6))
        plt.hist(times, bins='auto', alpha=0.7)
        plt.xlabel('Время решения (мс)')
        plt.ylabel('Количество формул')
        plt.title(f'Распределение времени решения - {dataset}')
        plt.yscale('log')
        plt.grid(True, alpha=0.3)

        output_file = self.output_dir / f'histogram_{dataset}.png'
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        plt.close()
        
        print(f"Гистограмма сохранена: {output_file}")
    
    def plot_time_vs_vars(self):
        """Строит график среднего времени ± 2σ по количеству переменных."""
        if not self.results:
            return

        data = {}
        for result in self.results:
            if result['time_ms'] is None or result['timeout']:
                continue
                
            key = (result['vars'], result['type'])
            if key not in data:
                data[key] = []
            data[key].append(result['time_ms'])
        
        vars_counts = sorted(set(r['vars'] for r in self.results if r['vars'] > 0))
        sat_means = []
        sat_stds = []
        unsat_means = []
        unsat_stds = []
        
        for vars_count in vars_counts:
            sat_times = data.get((vars_count, 'sat'), [])
            unsat_times = data.get((vars_count, 'unsat'), [])
            
            sat_means.append(np.mean(sat_times) if sat_times else 0)
            sat_stds.append(np.std(sat_times) if sat_times else 0)
            unsat_means.append(np.mean(unsat_times) if unsat_times else 0)
            unsat_stds.append(np.std(unsat_times) if unsat_times else 0)
        
        plt.figure(figsize=(12, 8))
        vars_counts = np.array(vars_counts)
        sat_means = np.array(sat_means)
        sat_stds = np.array(sat_stds)
        unsat_means = np.array(unsat_means)
        unsat_stds = np.array(unsat_stds)

        plt.fill_between(vars_counts, sat_means - 2*sat_stds, sat_means + 2*sat_stds, 
                        alpha=0.3, label='SAT ± 2σ')
        plt.fill_between(vars_counts, unsat_means - 2*unsat_stds, unsat_means + 2*unsat_stds, 
                        alpha=0.3, label='UNSAT ± 2σ')
        
        plt.plot(vars_counts, sat_means, 'o-', label='SAT среднее', linewidth=2)
        plt.plot(vars_counts, unsat_means, 's-', label='UNSAT среднее', linewidth=2)
        
        plt.xlabel('Количество переменных')
        plt.ylabel('Время решения (мс)')
        plt.title('Среднее время решения ± 2σ по количеству переменных')
        plt.yscale('log')
        plt.legend()
        plt.grid(True, alpha=0.3)
        
        output_file = self.output_dir / 'time_vs_vars.png'
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        plt.close()
        
        print(f"График времени сохранен: {output_file}")
    
    def plot_accuracy_vs_vars(self):
        """Строит график точности по количеству переменных."""
        if not self.results:
            return

        data = {}
        for result in self.results:
            if result['vars'] == 0:
                continue
                
            key = (result['vars'], result['type'])
            if key not in data:
                data[key] = {'correct': 0, 'total': 0}
            
            data[key]['total'] += 1
            if not result['timeout'] and result['actual'] == result['expected']:
                data[key]['correct'] += 1
        
        vars_counts = sorted(set(r['vars'] for r in self.results if r['vars'] > 0))
        sat_accuracies = []
        unsat_accuracies = []
        
        for vars_count in vars_counts:
            sat_data = data.get((vars_count, 'sat'), {'correct': 0, 'total': 0})
            unsat_data = data.get((vars_count, 'unsat'), {'correct': 0, 'total': 0})
            
            sat_acc = sat_data['correct'] / sat_data['total'] * 100 if sat_data['total'] > 0 else 0
            unsat_acc = unsat_data['correct'] / unsat_data['total'] * 100 if unsat_data['total'] > 0 else 0
            
            sat_accuracies.append(sat_acc)
            unsat_accuracies.append(unsat_acc)

        x = np.arange(len(vars_counts))
        width = 0.35
        
        plt.figure(figsize=(12, 8))
        bars1 = plt.bar(x - width/2, sat_accuracies, width, label='SAT', alpha=0.8)
        bars2 = plt.bar(x + width/2, unsat_accuracies, width, label='UNSAT', alpha=0.8)
        
        plt.xlabel('Количество переменных')
        plt.ylabel('Точность (%)')
        plt.title('Точность решения по количеству переменных')
        plt.xticks(x, vars_counts)
        plt.legend()
        plt.grid(True, alpha=0.3, axis='y')
        plt.ylim(0, 105)

        for bar in bars1:
            height = bar.get_height()
            plt.text(bar.get_x() + bar.get_width()/2., height + 1,
                    f'{height:.1f}%', ha='center', va='bottom', fontsize=8)
        
        for bar in bars2:
            height = bar.get_height()
            plt.text(bar.get_x() + bar.get_width()/2., height + 1,
                    f'{height:.1f}%', ha='center', va='bottom', fontsize=8)
        
        output_file = self.output_dir / 'accuracy_vs_vars.png'
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        plt.close()
        
        print(f"График точности сохранен: {output_file}")
    
    def run_benchmark(self, solver_type: str, max_iter: int = 1000, 
                     alpha: float = 0.3, seed: int = 42):
        """Запускает полный бенчмарк."""
        datasets = [
            ('uf20-91', 'sat'),
            ('uf50-218', 'sat'), ('uuf50-218', 'unsat'),
            ('uf75-325', 'sat'), ('uuf75-325', 'unsat'),
            # ('uf100-430', 'sat'), ('uuf100-430', 'unsat'),
            # ('uf125-538', 'sat'), ('uuf125-538', 'unsat'),
            # ('uf150-645', 'sat'), ('uuf150-645', 'unsat'),
            # ('uf175-753', 'sat'), ('uuf175-753', 'unsat'),
            # ('uf200-860', 'sat'), ('uuf200-860', 'unsat'),
            # ('uf225-960', 'sat'), ('uuf225-960', 'unsat'),
            # ('uf250-1065', 'sat'), ('uuf250-1065', 'unsat')
        ]
        
        print(f"Запуск бенчмарка с солвером: {solver_type}")
        print(f"Таймаут: {self.timeout}s")
        print(f"Директория вывода: {self.output_dir}")

        for dataset, expected_type in datasets:
            try:
                dataset_results = self.process_dataset(
                    dataset, expected_type, solver_type, max_iter, alpha, seed
                )
                self.results.extend(dataset_results)
            except Exception as e:
                print(f"Ошибка при обработке {dataset}: {e}")
                continue

        print(f"\n{'='*60}")
        print("Построение итоговых графиков...")
        print(f"{'='*60}")
        
        self.plot_time_vs_vars()
        self.plot_accuracy_vs_vars()

        total_instances = len(self.results)
        solved_instances = len([r for r in self.results if not r['timeout'] and r['actual'] is not None])
        timeout_instances = len([r for r in self.results if r['timeout']])
        
        print(f"\n{'='*60}")
        print("ИТОГОВАЯ СТАТИСТИКА")
        print(f"{'='*60}")
        print(f"Всего инстансов: {total_instances}")
        print(f"Решено: {solved_instances} ({solved_instances/total_instances*100:.1f}%)")
        print(f"Таймаут: {timeout_instances} ({timeout_instances/total_instances*100:.1f}%)")
        print(f"Графики сохранены в: {self.output_dir}")


def main():
    parser = argparse.ArgumentParser(description='SAT Solver Benchmarking Script')
    parser.add_argument('--solver', choices=['naive', 'grasp'], default='grasp',
                       help='Тип солвера (default: grasp)')
    parser.add_argument('--timeout', type=int, default=10,
                       help='Таймаут в секундах (default: %(default)s)')
    parser.add_argument('--output-dir', type=str, default='results',
                       help='Директория для сохранения графиков (default: %(default)s)')
    parser.add_argument('--max-iter', type=int, default=1000,
                       help='Максимальное количество итераций для GRASP (default: %(default)s)')
    parser.add_argument('--alpha', type=float, default=0.3,
                       help='Параметр alpha для GRASP (default: %(default)s)')
    parser.add_argument('--seed', type=int, default=42,
                       help='Начальное значение ГСПЧ (default: %(default)s)')
    
    args = parser.parse_args()

    solver_path = './build/sat_solver'
    if not os.path.exists(solver_path):
        print(f"Ошибка: Солвер не найден по пути {solver_path}")
        sys.exit(1)
    
    benchmark = SATSolverBenchmark(solver_path, args.output_dir, args.timeout)
    benchmark.run_benchmark(args.solver, args.max_iter, args.alpha, args.seed)


if __name__ == '__main__':
    main()
