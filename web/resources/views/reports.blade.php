<x-layout title="Reports">
    <h1>Reports</h1>
    <div class="scroll" tabindex="0" role="region" aria-label="Reports"><table>
        <thead>
            <tr>
                <th>When</th>
                <th>World</th>
                <th>From</th>
                <th>About</th>
                <th>What they did</th>
                <th>Handled</th>
            </tr>
        </thead>
        <tbody>
            @forelse ($reports as $report)
                <tr>
                    <td class="whole">{{ $report->reported_at }}</td>
                    <td>{{ $report->world }}</td>
                    <td>{{ $report->reporter }}</td>
                    <td class="name">{{ $report->name }}</td>
                    <td class="reason">{{ $report->reason }}</td>
                    <td class="whole">
                        @if ($report->handled_at)
                            {{ $report->handled_at }}
                        @else
                            <form method="post" action="/reports/{{ $report->id }}">
                                @csrf
                                <button>Handled</button>
                            </form>
                        @endif
                    </td>
                </tr>
            @empty
                <tr>
                    <td class="empty" colspan="6">Nobody has reported a player yet.</td>
                </tr>
            @endforelse
        </tbody>
    </table></div>
</x-layout>
