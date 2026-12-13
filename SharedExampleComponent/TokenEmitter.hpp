#pragma once
#include "Token.h"
#include <optional>
#include <concepts>

namespace ColorCode
{
	template<std::invocable<Token> OnToken>
	class TokenEmitter
	{
		OnToken m_onToken;
		std::optional<Token> m_pendingToken;
		size_t m_totalLength{};
		uint32_t m_plainTextStart{};
		
		void coalesceToken(Scope scope, uint32_t start, uint32_t length)
		{
			if (!m_pendingToken)
			{
				m_pendingToken.emplace(scope, start, length);
				return;
			}

			if (m_pendingToken->scope == scope)
				m_pendingToken->length += length;
			else
				m_onToken(*std::exchange(m_pendingToken, Token{ scope, start, length }));
		}
	public:
		template<typename Func>
		constexpr TokenEmitter(size_t totalLength, Func&& onToken) : m_totalLength(totalLength), m_onToken(std::forward<Func>(onToken))
		{
		}

		void Emit(Scope scope, uint32_t start, uint32_t length)
		{
			if (start > m_plainTextStart)
				coalesceToken(Scope::PlainText, m_plainTextStart, start - m_plainTextStart);

			coalesceToken(scope, start, length);
			m_plainTextStart = start + length;
		}

		~TokenEmitter()
		{
			if (m_totalLength > m_plainTextStart)
				coalesceToken(Scope::PlainText, m_plainTextStart, m_totalLength - m_plainTextStart);
			
			if (m_pendingToken)
				m_onToken(*m_pendingToken);
		}
	};

	template<typename Func>
	TokenEmitter(size_t, Func&&) -> TokenEmitter<Func>;
}